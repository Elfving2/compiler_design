#pragma once
#include "../intermediate_representation/IR.hpp"

class codeGen {
public:
    // In assembly mode numeric TAC is lowered to GNU x86-64 inline assembly.
    void generateCode(const IR& ir, bool assembly = false,
                      const std::string& path = "code_generation/codeGenOut.cpp") const;
};
