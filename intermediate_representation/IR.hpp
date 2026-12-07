#pragma once
#include "../syntax_analysis/Node.h"
#include "IRStructs.hpp"
#include <map>

// AST -> typed three-address code, grouped into a CFG for each function.
class IR {
public:
    std::vector<CFG> functions;
    std::vector<ClassIR> classes;
    std::vector<Operand> globals;
    void generate(Node* root);
    void generateCFG(const std::string& path = "intermediate_representation/cfg.dot") const;
private:
    CFG* function = nullptr;
    BB* block = nullptr;
    int temporaryCounter = 0, blockCounter = 0, variableCounter = 0;
    std::vector<std::map<std::string, Operand>> scopes;
    std::map<std::string, Operand> globalNames;
    std::map<std::string, std::map<std::string, Operand>> fields;
    std::map<std::string, std::string> returns;
    std::vector<std::pair<BB*, BB*>> loops;
    BB* newBlock();
    Operand temporary(const std::string& type);
    Operand lookup(const std::string& name) const;
    void emit(const std::string& op, Operand result = {}, std::vector<Operand> args = {});
    void jump(BB* target);
    void branch(Operand condition, BB* yes, BB* no);
    void startFunction(const std::string& name, const std::string& owner,
                       const std::string& type, bool constructor = false);
    Operand expression(Node* node);
    Operand call(Node* node, Operand receiver = {});
    void statement(Node* node);
    void declaration(Node* node, bool existing = false);
};
