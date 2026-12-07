#pragma once
#include "iostream"
#include "semantic_analysis.h"
#include "scope.h"
#include "type/variable_declaration.h"
#include "../syntax_analysis/Node.h"
#include "unordered_map"
#include "memory"
#include "vector"
#include "type/function.h"
#include "type/class.h"
#include <stdexcept>


struct SemanticAnalysis {
    private:
        Scope * currentScope = nullptr;
        std::vector<std::unique_ptr<Scope>> scopes;
        std::vector<std::unique_ptr<Symbol>> symbols;
        int loopDepth = 0;
        std::vector<std::string> returnTypes;
        std::string checkFunctionCall(Node* node);
        std::string checkFunctionCall(Node * node , FunctionSymbol * function);
        

        void enterScope();
        void leaveScope();
        void visit(Node * node);

        

    public:
        void run(Node *root);
        VariableDeclaration checkVariableDeclaration(Node * node);
        void checkAssignments(Node * node );
        std::string getExpressionType(Node * node);
        std::string checkCallChain(Node* node, std::string resultType);
        void registerFunction(Node * node);
        void registerClasses(Node* node);
        void registerClassMembers(Node* node);
        void checkDeclaredType(const std::string& type);

};