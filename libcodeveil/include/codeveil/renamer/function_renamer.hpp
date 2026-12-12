#ifndef CODEVEIL_FUNCTION_RENAMER_HPP
#define CODEVEIL_FUNCTION_RENAMER_HPP

#include "llvm/ADT/StringRef.h"
#include "llvm/IR/Module.h"

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

using NamePool = std::vector<std::string>;

/// @brief Reads candidate names in file order and removes duplicates.
std::optional<NamePool> readNamePool(llvm::StringRef path);

/// @brief Renames eligible functions and returns their count.
/// Returns nullopt if the pool is exhausted before a complete plan is built.
std::optional<std::size_t> renameFunctions(llvm::Module &module, bool localOnly,
                                           const NamePool *pool);

#endif
