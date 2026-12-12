add_executable(codeveil src/main.cpp)
target_link_libraries(codeveil PRIVATE CodeVeil::LLVMIR LLVMIRReader)
