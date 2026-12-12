#pragma once

#include "llvm/IR/Module.h"

/// Import a template file or every .ll template in a directory.
bool importFunctionPool(llvm::Module &module, llvm::StringRef path);
