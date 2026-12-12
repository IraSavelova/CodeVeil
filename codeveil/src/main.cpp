#include <codeveil/inserter/function_pool.hpp>
#include <codeveil/inserter/unreachable_block.hpp>
#include <codeveil/renamer/function_renamer.hpp>
#include <codeveil/renamer/variable_renamer.hpp>

#include "llvm/IR/LLVMContext.h"
#include "llvm/IR/Module.h"
#include "llvm/IR/Verifier.h"
#include "llvm/IRReader/IRReader.h"
#include "llvm/Support/CommandLine.h"
#include "llvm/Support/FileSystem.h"
#include "llvm/Support/SourceMgr.h"
#include "llvm/Support/ToolOutputFile.h"
#include "llvm/Support/raw_ostream.h"

#include <optional>
#include <string>

int main(int argc, char **argv) {
  llvm::cl::opt<std::string> input(llvm::cl::Positional, llvm::cl::Required,
                                   llvm::cl::desc("<input.ll or input.bc>"));
  llvm::cl::opt<std::string> output("o", llvm::cl::desc("Output textual IR"),
                                    llvm::cl::init("-"));
  llvm::cl::opt<bool> localOnly(
      "local-only",
      llvm::cl::desc("Rename only internal and private functions"));
  llvm::cl::opt<std::string> namePool(
      "name-pool",
      llvm::cl::desc("Read candidate names from a file, one per line"));
  llvm::cl::opt<bool> globals(
      "rename-globals", llvm::cl::desc("Rename internal/private globals"));
  llvm::cl::opt<bool> locals(
      "rename-locals", llvm::cl::desc("Rename arguments and SSA results"));
  llvm::cl::opt<std::string> variableNames(
      "variable-name-pool", llvm::cl::desc("Variable names, one per line"));
  llvm::cl::opt<bool> insertBlock(
      "insert-unreachable-block",
      llvm::cl::desc("Insert one unreachable block at a random block boundary "
                     "per function definition"));
  llvm::cl::opt<std::string> functionPool(
      "function-pool",
      llvm::cl::desc("Import a .ll template or all templates in a directory"));
  llvm::cl::ParseCommandLineOptions(argc, argv,
                                    "Rename LLVM IR function definitions\n");

  llvm::LLVMContext context;
  llvm::SMDiagnostic diagnostic;
  auto module = llvm::parseIRFile(input, diagnostic, context);
  if (!module) {
    diagnostic.print(argv[0], llvm::errs());
    return 1;
  }
  if (llvm::verifyModule(*module, &llvm::errs())) {
    return 1;
  }

  std::optional<NamePool> variablePool;
  if (variableNames.getNumOccurrences()) {
    if (!globals && !locals) {
      llvm::errs() << "--variable-name-pool requires --rename-globals or "
                      "--rename-locals\n";
      return 1;
    }
    variablePool = readNamePool(variableNames);
    if (!variablePool) {
      return 1;
    }
  }
  std::optional<NamePool> pool;
  if (namePool.getNumOccurrences() != 0) {
    pool = readNamePool(namePool);
    if (!pool) {
      return 1;
    }
  }
  const auto variables = renameVariables(
      *module, globals, locals, variablePool ? &*variablePool : nullptr);
  if (!variables) {
    return 1;
  }
  const auto renamed =
      renameFunctions(*module, localOnly, pool ? &*pool : nullptr);
  if (!renamed) {
    return 1;
  }
  if (insertBlock) {
    for (auto &function : *module) {
      insertUnreachableBlock(function);
    }
  }
  if (functionPool.getNumOccurrences() &&
      !importFunctionPool(*module, functionPool)) {
    return 1;
  }
  if (llvm::verifyModule(*module, &llvm::errs())) {
    return 1;
  }

  std::error_code error;
  llvm::ToolOutputFile file(output, error, llvm::sys::fs::OF_Text);
  if (error) {
    llvm::errs() << output << ": " << error.message() << '\n';
    return 1;
  }
  std::string printedIR;
  llvm::raw_string_ostream printed(printedIR);
  module->print(printed, nullptr);
  llvm::StringRef remaining(printedIR);
  while (!remaining.empty()) {
    auto [line, rest] = remaining.split('\n');
    constexpr llvm::StringLiteral comment = "; No predecessors!";
    if (line.ends_with(comment)) {
      const auto label = line.drop_back(comment.size()).rtrim();
      if (!label.starts_with(";") && label.ends_with(":")) {
        line = label;
      }
    }
    file.os() << line << '\n';
    remaining = rest;
  }
  if (output == "-") {
    file.os().flush();
  } else {
    file.os().close();
  }
  if (file.os().has_error()) {
    llvm::errs() << output << ": " << file.os().error().message() << '\n';
    file.os().clear_error();
    return 1;
  }
  file.keep();
  if (globals || locals) {
    llvm::errs() << "Renamed " << *variables << " variable(s)\n";
  }

  llvm::errs() << "Renamed " << *renamed << " function(s)\n";
  return 0;
}
