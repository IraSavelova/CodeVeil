#include <codeveil/renamer/function_renamer.hpp>

#include "llvm/ADT/StringSet.h"
#include "llvm/IR/Module.h"
#include "llvm/Support/MemoryBuffer.h"
#include "llvm/Support/raw_ostream.h"

#include <utility>

std::optional<NamePool> readNamePool(llvm::StringRef path) {
    auto file = llvm::MemoryBuffer::getFile(path);
    if (!file) {
        llvm::errs() << path << ": " << file.getError().message() << '\n';
        return std::nullopt;
    }

    NamePool pool;
    llvm::StringSet<> entries;
    llvm::StringRef remaining = (*file)->getBuffer();
    while (!remaining.empty()) {
        auto [line, rest] = remaining.split('\n');
        remaining = rest;
        const llvm::StringRef name = line.trim();
        if (name.empty()) {
            continue;
        }
        if (name.contains('\0') || name.starts_with("llvm.") || name.front() == '\1') {
            llvm::errs() << path << ": invalid or reserved name: " << name << '\n';
            return std::nullopt;
        }
        if (entries.insert(name).second) {
            pool.push_back(name.str());
        }
    }
    return pool;
}

/// @brief Selects the next candidate using the current naming policy.
static std::optional<std::string> selectCandidate(const llvm::Function &, const NamePool *pool,
                                           std::size_t &nextCandidate) {
    if (!pool) {
        return "renamed_fn_" + std::to_string(++nextCandidate);
    }
    if (nextCandidate == pool->size()) {
        return std::nullopt;
    }
    return (*pool)[nextCandidate++];
}

std::optional<std::size_t> renameFunctions(llvm::Module &module, bool localOnly,
                                           const NamePool *pool) {
    struct Rename {
        llvm::Function *function;
        std::string name;
    };
    std::vector<Rename> planned;
    llvm::StringSet<> reserved;
    std::size_t nextCandidate = 0;
    for (llvm::Function &function : module) {
        if (function.getName() == "main" || function.isDeclaration() ||
            function.isIntrinsic() || (localOnly && !function.hasLocalLinkage())) {
            continue;
        }

        std::optional<std::string> name;
        do {
            name = selectCandidate(function, pool, nextCandidate);
            if (!name) {
                llvm::errs() << "Name pool exhausted while renaming "
                             << function.getName() << '\n';
                return std::nullopt;
            }
        } while (module.getNamedValue(*name) || !reserved.insert(*name).second);

        planned.push_back({&function, std::move(*name)});
    }
    for (const Rename &rename : planned) {
        rename.function->setName(rename.name);
    }
    return planned.size();
}
