#include <codeveil/inserter/unreachable_block.hpp>

#include "llvm/IR/BasicBlock.h"
#include "llvm/IR/IRBuilder.h"


#include <iterator>
#include <random>

llvm::UnreachableInst *appendUnreachableBlock(llvm::Function &function) {
    if (function.isDeclaration()) {
        return nullptr;
    }
    auto *block = llvm::BasicBlock::Create(function.getContext(), "codeveil.dead", &function);
    llvm::IRBuilder<> builder(block);
    return builder.CreateUnreachable();
}

llvm::UnreachableInst *insertUnreachableBlock(llvm::Function &function) {
    if (function.isDeclaration()) {
        return nullptr;
    }
    static thread_local std::mt19937 generator(std::random_device{}());
    std::uniform_int_distribution<std::size_t> position(1, function.size());
    const auto before = std::next(function.begin(), position(generator));
    auto *terminator = appendUnreachableBlock(function);
    if (before != function.end()) {
        terminator->getParent()->moveBefore(&*before);
    }
    return terminator;
}
