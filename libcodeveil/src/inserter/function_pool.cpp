#include <codeveil/inserter/function_pool.hpp>

#include "llvm/IR/Verifier.h"
#include "llvm/IRReader/IRReader.h"
#include "llvm/Linker/Linker.h"
#include "llvm/Support/SourceMgr.h"

#include <algorithm>
#include <filesystem>
#include <iterator>
#include <random>
#include <vector>

static bool importTemplate(llvm::Module &destination, const std::string &path,
                           std::mt19937 &random) {
    llvm::SMDiagnostic diagnostic;
    auto source = llvm::parseIRFile(path, diagnostic, destination.getContext());
    if (!source) {
        diagnostic.print("codeveil", llvm::errs());
        return false;
    }
    if (llvm::verifyModule(*source, &llvm::errs())) {
        return false;
    }
    llvm::Function *body = nullptr;
    for (auto &function : *source) {
        if (function.isDeclaration()) {
            continue;
        }
        if (body) {
            llvm::errs() << path << ": expected exactly one function definition\n";
            return false;
        }
        body = &function;
    }
    if (!body || !body->hasName() || destination.getNamedValue(body->getName())) {
        llvm::errs() << path << ": missing template function or name already in use\n";
        return false;
    }
    for (auto &global : source->globals()) {
        if (!global.hasLocalLinkage() || !global.isConstant()) {
            llvm::errs() << path << ": expected local constant data: " << global.getName() << '\n';
            return false;
        }
    }
    if (!source->getModuleInlineAsm().empty() || !source->alias_empty() || !source->ifunc_empty()) {
        llvm::errs() << path << ": expected a function template and constant data\n";
        return false;
    }
    const auto name = body->getName().str();
    // The linker may omit unreferenced internal definitions. Import the root
    // explicitly, then make the imported function local to the destination.
    body->setLinkage(llvm::GlobalValue::ExternalLinkage);
    if (source->getDataLayoutStr().empty()) {
        source->setDataLayout(destination.getDataLayout());
    }
    if (llvm::Linker::linkModules(destination, std::move(source))) {
        llvm::errs() << path << ": template link failed\n";
        return false;
    }
    auto *imported = destination.getFunction(name);
    imported->setLinkage(llvm::GlobalValue::InternalLinkage);

    auto &functions = destination.getFunctionList();
    const auto position = std::uniform_int_distribution<std::size_t>(0, functions.size() - 1)(random);
    // Select a gap among the other functions, irrespective of linker order.
    functions.splice(functions.end(), functions, imported->getIterator());
    functions.splice(std::next(functions.begin(), position), functions, imported->getIterator());
    return true;
}

bool importFunctionPool(llvm::Module &module, llvm::StringRef path) {
    const std::filesystem::path location(path.str());
    std::error_code error;
    std::vector<std::filesystem::path> files;
    if (std::filesystem::is_directory(location, error)) {
        std::filesystem::directory_iterator it(location, error), end;
        while (!error && it != end) {
            if (it->path().extension() == ".ll" && it->is_regular_file(error)) {
                files.push_back(it->path());
            }
            if (!error) {
                it.increment(error);
            }
        }
        std::sort(files.begin(), files.end());
    } else {
        files.push_back(location);
    }
    if (error || files.empty()) {
        llvm::errs() << path << ": " << (error ? error.message() : "no .ll templates") << '\n';
        return false;
    }
    std::mt19937 random(std::random_device{}());
    for (const auto &file : files) {
        if (!importTemplate(module, file.string(), random)) {
            return false;
        }
    }
    return true;
}
