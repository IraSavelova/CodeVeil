#pragma once

#include "llvm/IR/Function.h"
#include "llvm/IR/Instructions.h"

/// Appends a block without incoming edges. Insert template instructions
/// before the returned terminator. Declarations have no body and return
/// nullptr.
llvm::UnreachableInst *appendUnreachableBlock(llvm::Function &function);

/// Inserts a predecessor-free block at a random block boundary after entry.
llvm::UnreachableInst *insertUnreachableBlock(llvm::Function &function);
