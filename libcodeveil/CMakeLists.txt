add_library(codeveil_llvm_ir STATIC src/renamer/function_renamer.cpp
    src/renamer/variable_renamer.cpp
    src/inserter/unreachable_block.cpp
    src/inserter/function_pool.cpp)
add_library(CodeVeil::LLVMIR ALIAS codeveil_llvm_ir)
target_include_directories(codeveil_llvm_ir PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_include_directories(codeveil_llvm_ir SYSTEM PUBLIC ${LLVM_INCLUDE_DIRS})
target_compile_definitions(codeveil_llvm_ir PUBLIC ${LLVM_DEFINITIONS})
target_compile_features(codeveil_llvm_ir PUBLIC cxx_std_20)
target_link_libraries(codeveil_llvm_ir PUBLIC LLVMCore PRIVATE LLVMIRReader LLVMLinker)
