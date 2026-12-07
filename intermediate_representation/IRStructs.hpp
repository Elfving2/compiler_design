#pragma once
#include <map>
#include <memory>
#include <string>
#include <vector>

struct Operand {
    std::string name, type;
};
struct TAC {
    std::string op;
    Operand result;
    std::vector<Operand> args;
};
struct BB {
    std::string name;
    std::vector<TAC> instructions;
    std::vector<BB*> successors;
    bool terminated = false;
};
struct CFG {
    std::string name, owner, returnType;
    bool constructor = false;
    std::vector<Operand> parameters, locals;
    std::vector<std::unique_ptr<BB>> blocks;
    BB* entry = nullptr;
};
struct ClassIR {
    std::string name;
    std::vector<Operand> fields;
};
