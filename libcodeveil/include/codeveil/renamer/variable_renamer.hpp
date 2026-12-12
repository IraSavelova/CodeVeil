#pragma once

#include <codeveil/renamer/function_renamer.hpp>

/// @brief Rename internal/private globals and/or arguments and SSA results.
/// Candidate selection restarts for each local scope. An exhausted pool
/// returns nullopt before any variable name is changed.
std::optional<std::size_t> renameVariables(llvm::Module &module, bool globals,
                                           bool locals,
                                           const NamePool *variablePool);
