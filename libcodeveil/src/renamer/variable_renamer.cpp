#include <codeveil/renamer/variable_renamer.hpp>

#include "llvm/ADT/StringSet.h"
#include "llvm/IR/ValueSymbolTable.h"
#include "llvm/Support/raw_ostream.h"

#include <utility>

std::optional<std::size_t> renameVariables(llvm::Module &module, bool globals,
                                           bool locals, const NamePool *variablePool) {
    std::vector<std::pair<llvm::Value *, std::string>> plan;
    auto planScope = [&](const std::vector<llvm::Value *> &values,
                         const llvm::ValueSymbolTable &symbols, llvm::StringRef scope) {
        std::size_t next = 0;
        llvm::StringSet<> reserved;
        for (auto *value : values) {
            std::string name;
            do {
                if (variablePool && next == variablePool->size()) {
                    llvm::errs() << "Variable name pool exhausted in " << scope << '\n';
                    return false;
                }
                name = variablePool ? (*variablePool)[next] : "renamed_var_" + std::to_string(next + 1);
                ++next;
            } while (name.empty() || symbols.lookup(name) || !reserved.insert(name).second);
            plan.emplace_back(value, std::move(name));
        }
        return true;
    };

    if (globals) {
        std::vector<llvm::Value *> values;
        for (auto &global : module.globals()) {
            if (global.hasLocalLinkage() && !global.isDeclaration() &&
                !global.getName().starts_with("llvm.")) {
                values.push_back(&global);
            }
        }
        if (!planScope(values, module.getValueSymbolTable(), "module globals")) {
            return std::nullopt;
        }
    }

    if (locals) {
        for (auto &function : module) {
            if (function.isDeclaration()) {
                continue;
            }
            std::vector<llvm::Value *> values;
            for (auto &argument : function.args()) {
                values.push_back(&argument);
            }
            for (auto &block : function) {
                for (auto &instruction : block) {
                    if (!instruction.getType()->isVoidTy()) {
                        values.push_back(&instruction);
                    }
                }
            }
            if (!values.empty() && !planScope(values, *function.getValueSymbolTable(), function.getName())) {
                return std::nullopt;
            }
        }
    }

    for (const auto &[value, name] : plan) {
        value->setName(name);
    }
    return plan.size();
}
