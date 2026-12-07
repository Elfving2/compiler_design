#include "semantic_analysis.h"

void SemanticAnalysis::run(Node *root) {
    // Traverse the AST and perform semantic analysis
    // For example, check for variable declarations, type checking, etc.
    this->currentScope = nullptr;
    this->scopes.clear();
    this->symbols.clear();
    this->loopDepth = 0;
    this->returnTypes.clear();

    enterScope();

    registerClasses(root);
    registerClassMembers(root);

    const bool standaloneBlock = root != nullptr && root->type == "ScopeBlock";

    if (standaloneBlock) {
        this->returnTypes.push_back("int");
    }

    visit(root);

    if (standaloneBlock) {
        this->returnTypes.pop_back();
    }


    leaveScope();
}

VariableDeclaration SemanticAnalysis::checkVariableDeclaration(Node * node) {
    std::string name, type;
    bool is_volatile = false;
    Node* initializer = nullptr;

    for (Node* child : node->children) {
        if (child->type == "Modifier") {
            is_volatile = child->value == "volatile";
        }
        else if (child->type == "Identifier" && name.empty()) {
            name = child->value;
        }
        else if (child->type == "Type") {
            type = child->value;
        }
        else {
            initializer = child;
        }
    }
    
    checkDeclaredType(type);

    if (initializer != nullptr) {
        const std::string initializerType = getExpressionType(initializer);

        if (initializerType == "void") {
            throw std::invalid_argument(
                "Cannot initialize variable with void: " + name
            );
        }

        return VariableDeclaration(
            name, type, is_volatile, initializerType
        );
    }

    return VariableDeclaration(name, type, is_volatile);
}

void SemanticAnalysis::checkAssignments(Node * node) {
    Node * target = node->children.front();
    Node * expression = node->children.back();

    Node* targetVariable = target;

    if (target->type == "Array") {
        targetVariable = target->children.front();
    }

    if (targetVariable->type != "Identifier" ||
        !targetVariable->children.empty()) {
        throw std::invalid_argument(
            "Assignment target must be a variable or its array element"
        );
    }

    const std::string targetName = targetVariable->value;

    /*
    1. Check if the target variable has been declared (lookup(targetName))
    2. Check if the target variable can change value (is not volatile)
    3. do getExpressionType(expression) to validate the type
    4. compare type and target type.
    */ 

    Symbol* symbol = this->currentScope->getSymbol(targetName);
    if (symbol == nullptr) throw std::invalid_argument("Variable not declared: " + targetName);

    auto * variable = dynamic_cast<VariableDeclaration*>(symbol);

    // Validate so that we get a varible and not another type
    if (variable == nullptr) {
        throw std::invalid_argument("Not a variable: " + targetName);
    }
    // Check if the variable is volatile (can be changed)
    if (!variable->isVolatile()) {
        throw std::invalid_argument(
            "Variable cannot be changed: " + targetName
        );
    }

    const std::string expectedType = getExpressionType(target);
    const std::string actualType = getExpressionType(expression);

    if (expectedType != actualType) {
        throw std::invalid_argument(
            "Type mismatch for '" + targetName +
            "': expected " + expectedType +
            ", got " + actualType
        );
    }

}


std::string SemanticAnalysis::getExpressionType(Node * node) {
    // kan ta bort detta behövs egentligen inte 

    if (node == nullptr) {
        throw std::invalid_argument("Missing expression");
    }

    if (node->type == "Value") {
        return node->children.front()->value;
    }

    if (node->type == "Identifier") {
        Symbol* symbol = this->currentScope->getSymbol(node->value);

        if (symbol == nullptr) {
            throw std::invalid_argument(
                "Undeclared variable: " + node->value
            );
        }

        auto* variable = dynamic_cast<VariableDeclaration*>(symbol);

        if (variable == nullptr) {
            throw std::invalid_argument(
                "Not a variable: " + node->value
            );
        }
        std::string resultType = variable->getType();
        
        for (Node* call : node->children) {
            if (call->type != "function_call") {
                throw std::invalid_argument(
                    "Unsupported member expression"
                );
            }
            if (call->value == "length" && call->children.empty()) {
                const bool isArray =
                    resultType.size() >= 2 &&
                    resultType.compare(resultType.size() - 2, 2, "[]") == 0;

                if (!isArray) {
                    throw std::invalid_argument(
                        ".length requires an array, got " + resultType
                    );
                }

                resultType = "int";
                continue;
            }


            // Parsern representerar .length utan Arguments.
            if (call->children.empty()) {
                throw std::invalid_argument(
                    "Member access not implemented: " + call->value
                );
            }

            Symbol* typeSymbol =
                this->currentScope->getSymbol(resultType);

            auto* classSymbol = dynamic_cast<ClassSymbol*>(typeSymbol);

            if (classSymbol == nullptr ||
                classSymbol->getMembersScope() == nullptr) {
                throw std::invalid_argument(
                    "Not a known class type: " + resultType
                );
            }

            Symbol* member =
                classSymbol->getMembersScope()->getLocalSymbol(call->value);

            auto* method = dynamic_cast<FunctionSymbol*>(member);

            if (method == nullptr) {
                throw std::invalid_argument(
                    "Unknown method '" + call->value +
                    "' in class " + resultType
                );
            }

            resultType = checkFunctionCall(call, method);
        }

        return resultType;
    }

    if (node->type == "function_call") {
        return checkFunctionCall(node);
    }



    if (node->type == "Less_than" ||
        node->type == "Greater_than" ||
        node->type == "Less_than_or_equal_to" ||
        node->type == "Greater_than_or_equal_to") {

        const std::string leftType = getExpressionType(node->children.front());

        const std::string rightType = getExpressionType(node->children.back());

        // Här använder vi strikt typmatchning för tal.
        if (leftType != rightType ||
            (leftType != "int" && leftType != "float")) {
            throw std::invalid_argument(
                "Invalid comparison between " +
                leftType + " and " + rightType
            );
        }
        return "boolean";
    }

    if (node->type == "Equal_to" ||
        node->type == "Not_equal_to") {

        const std::string leftType =
            getExpressionType(node->children.front());

        const std::string rightType =
            getExpressionType(node->children.back());

        if (leftType != rightType ||
            (leftType != "int" &&
            leftType != "float" &&
            leftType != "boolean")) {
            throw std::invalid_argument(
                "Invalid equality comparison between " +
                leftType + " and " + rightType
            );
        }
        return "boolean";
    }

    if (node->type == "And" || node->type == "Or") {
        const std::string leftType =
            getExpressionType(node->children.front());

        const std::string rightType =
            getExpressionType(node->children.back());

        if (leftType != "boolean" || rightType != "boolean") {
            throw std::invalid_argument(
                "Logical operators require boolean operands"
            );
        }
        return "boolean";
    }

    if (node->type == "!") {
        const std::string operandType =
            getExpressionType(node->children.front());

        if (operandType != "boolean") {
            throw std::invalid_argument(
                "Logical negation requires a boolean operand"
            );
        }
        return "boolean";
    }





    if (node->type == "Add" ||
        node->type == "Minus" ||
        node->type == "Multiply" ||
        node->type == "Divide" ||
        node->type == "Power") {

        const std::string leftType =
            getExpressionType(node->children.front());

        const std::string rightType =
            getExpressionType(node->children.back());

        const bool leftIsNumeric =
            leftType == "int" || leftType == "float";

        const bool rightIsNumeric =
            rightType == "int" || rightType == "float";

        if (!leftIsNumeric || !rightIsNumeric) {
            throw std::invalid_argument(
                "Invalid arithmetic between " +
                leftType + " and " + rightType
            );
        }

        if (leftType == "float" || rightType == "float") {
            return "float";
        }

        return "int";
    }
 

    // Just nu gör vi denna delen på flera ställen av koden kan refactoras senare 
    if (node->type == "Array_literal") {
        const std::string elementType =
            node->children.front()->value;

        for (Node* child : node->children) {
            if (child->type == "Type") {
                continue;
            }

            const std::string actualType = getExpressionType(child);

            if (actualType != elementType) {
                throw std::invalid_argument(
                    "Wrong list element type: expected " +
                    elementType + ", got " + actualType
                );
            }
        }

        return elementType + "[]";
    }
    if (node->type == "Array") {
        Node* array = node->children.front();
        Node* index = node->children.back()->children.front();

        const std::string arrayType = getExpressionType(array);

        const bool isArray =
            arrayType.size() >= 2 &&
            arrayType.compare(arrayType.size() - 2, 2, "[]") == 0;

        if (!isArray) {
            throw std::invalid_argument(
                "Cannot index non-array type: " + arrayType
            );
        }

        if (getExpressionType(index) != "int") {
            throw std::invalid_argument(
                "Array index must be int"
            );
        }
        return arrayType.substr(0, arrayType.size() - 2);
    }

    throw std::invalid_argument("Type checking not implemented for: " + node->type);
}

void SemanticAnalysis::enterScope() {
    auto scope = std::make_unique<Scope>(this->currentScope);
    this->currentScope = scope.get();
    this->scopes.push_back(std::move(scope));
}

void SemanticAnalysis::leaveScope() {
    this->currentScope = this->currentScope->getParent();
}


void SemanticAnalysis::visit(Node * node) {
    if (node == nullptr) return;

    for (Node * child : node->children) {

        if (child->type == "varDecl") {
            auto decl = std::make_unique<VariableDeclaration>(checkVariableDeclaration(child));
            this->currentScope->insert(decl->getName(), decl.get());
            this->symbols.push_back(std::move(decl));
        }
        else if (child->type == "Assign") {
            checkAssignments(child);
        }
        else if (child->type == "Class") {
            auto* classInfo = dynamic_cast<ClassSymbol*>(
                this->currentScope->getLocalSymbol(child->value)
            );

            if (classInfo == nullptr) {
                throw std::invalid_argument(
                    "Class was not registered: " + child->value
                );
            }

            Scope* previousScope = this->currentScope;
            this->currentScope = classInfo->getMembersScope();

            for (Node* member : child->children) {
                if (member->type == "varDecl") {
                    checkVariableDeclaration(member);
                } else {
                    Node wrapper;
                    wrapper.children.push_back(member);
                    visit(&wrapper);
                }
            }
            this->currentScope = previousScope;
        }
        else if (child->type == "ScopeBlock") {
            enterScope();
            visit(child);
            leaveScope();
        }
        else if (child->type == "Break") {
            if (this->loopDepth == 0) {
                throw std::invalid_argument(
                    "break is only allowed inside a loop"
                );
            }
        }
        else if (child->type == "Continue") {
            if (this->loopDepth == 0) {
                throw std::invalid_argument(
                    "continue is only allowed inside a loop"
                );
            }
        }

        else if (child->type == "function_def") {
            std::string name;
            std::string returnType;
            std::vector<std::string> parameterTypes;

            Node* parameters = nullptr;
            Node* body = nullptr;

            // Läs funktionens signatur och hitta kroppen.
            for (Node* member : child->children) {
                if (member->type == "Identifier") {
                    name = member->value;
                }
                else if (member->type == "Return_type") {
                    returnType = member->children.front()->value;
                }
                else if (member->type == "Parameters") {
                    parameters = member;

                    for (Node* parameter : parameters->children) {
                        // Parameter har Identifier först och Type sist.
                        parameterTypes.push_back(
                            parameter->children.back()->value
                        );
                    }
                }
                else if (member->type == "ScopeBlock") {
                    body = member;
                }
            }
            // registerFunction(child);
            enterScope();
            if (parameters != nullptr) {
                for (Node* parameter : parameters->children) {
                    const std::string parameterName =
                        parameter->children.front()->value;

                    const std::string parameterType =
                        parameter->children.back()->value;

                    auto variable = std::make_unique<VariableDeclaration>(
                        parameterName,
                        parameterType,
                        false
                    );

                    this->currentScope->insert(
                        parameterName, variable.get()
                    );

                    this->symbols.push_back(std::move(variable));
                }
            }
            
            this->returnTypes.push_back(returnType);
            visit(body);
            this->returnTypes.pop_back();
            leaveScope();
        }

        else if (child->type == "Main") {
            enterScope();
            this->returnTypes.push_back("int");

            visit(child);

            this->returnTypes.pop_back();
            leaveScope();
        }
        else if (child->type == "For_loop") {
            enterScope();

            auto part = child->children.begin();

            // Eventuell initiering.
            if (part != child->children.end() &&
                ((*part)->type == "varDecl" ||
                (*part)->type == "Assign") &&
                (*part)->value == "1") {

                // visit() hanterar barn, så använd en tillfällig behållare.
                Node wrapper;
                wrapper.children.push_back(*part);
                visit(&wrapper);
                ++part;
            }

            // Eventuellt villkor: uppdateringen är alltid Assign med value "2".
            if (part != child->children.end() &&
                !((*part)->type == "Assign" && (*part)->value == "2")) {

                if (getExpressionType(*part) != "boolean") {
                    throw std::invalid_argument(
                        "For-loop condition must be boolean"
                    );
                }

                ++part;
            }

            // Uppdatering.
            if (part != child->children.end()) {
                checkAssignments(*part);
                ++part;
            }

            ++this->loopDepth;
            for (; part != child->children.end(); ++part) {
                Node wrapper;
                wrapper.children.push_back(*part);
                visit(&wrapper);
            }
            --this->loopDepth;

            leaveScope();
        }
        else if (child->type == "If_statement") {
            Node* condition = child->children.front();

            if (getExpressionType(condition) != "boolean") {
                throw std::invalid_argument(
                    "If condition must be boolean"
                );
            }

            auto branch = child->children.begin();
            ++branch; // Hoppa över villkoret.

            for (; branch != child->children.end(); ++branch) {
                Node wrapper;
                wrapper.children.push_back(*branch);
                visit(&wrapper);
            }  
        }
        else if (child->type == "Return") {
            if (this->returnTypes.empty()) {
                throw std::invalid_argument(
                    "return is only allowed inside a function or main"
                );
            }

            const std::string& expectedType = this->returnTypes.back();

            if (expectedType == "void") {
                throw std::invalid_argument(
                    "A void function cannot return a value"
                );
            }

            const std::string actualType =
                getExpressionType(child->children.front());

            if (actualType != expectedType) {
                throw std::invalid_argument(
                    "Return type mismatch: expected " +
                    expectedType + ", got " + actualType
                );
            }
        }
        else if (child->type == "function_call") {
            checkFunctionCall(child);
        }
        else if (child->type == "Identifier") {
            getExpressionType(child);
        }
        else if (child->type == "Print") {
            const std::string type =
                getExpressionType(child->children.front());
            if (type == "void") {
                throw std::invalid_argument(
                    "Cannot print a void expression"
                );
                
            }
        }
        else {
            visit(child);
        }
    }
}

std::string SemanticAnalysis::checkFunctionCall(Node* node) {
    Symbol* symbol = this->currentScope->getSymbol(node->value);

    if (symbol == nullptr) {
        throw std::invalid_argument(
            "Undeclared function: " + node->value
        );
    }

    auto* classSymbol = dynamic_cast<ClassSymbol*>(symbol);
    if (classSymbol != nullptr) {
        if (node->children.empty() ||
            node->children.front()->type != "Arguments") {
            throw std::invalid_argument(
                "Invalid constructor call: " + node->value
            );
        }

        Node* arguments = node->children.front();

        if (!arguments->children.empty()) {
            throw std::invalid_argument(
                "Constructor takes no arguments: " + node->value
            );
        }

        return checkCallChain(node, classSymbol->getName());
    }
    

    auto* function = dynamic_cast<FunctionSymbol*>(symbol);

    if (function == nullptr) {
        throw std::invalid_argument(
            "Not a function: " + node->value
        );
    }
    return checkCallChain(node, checkFunctionCall(node, function));
}


std::string SemanticAnalysis::checkFunctionCall(
    Node* node,
    FunctionSymbol* function
) {
    if (node->children.empty() ||
        node->children.front()->type != "Arguments") {
        throw std::invalid_argument("Invalid function call");
    }

    Node* arguments = node->children.front();
    const auto& expectedTypes = function->getParameterTypes();

    if (arguments->children.size() != expectedTypes.size()) {
        throw std::invalid_argument(
            "Wrong number of arguments for: " + node->value
        );
    }

    std::size_t index = 0;

    for (Node* argument : arguments->children) {
        const std::string actualType = getExpressionType(argument);

        if (actualType == "void" ||
            actualType != expectedTypes[index]) {
            throw std::invalid_argument(
                "Argument " + std::to_string(index + 1) +
                " for '" + node->value +
                "': expected " + expectedTypes[index] +
                ", got " + actualType
            );
        }

        ++index;
    }

    return function->getReturnType();
}


std::string SemanticAnalysis::checkCallChain(
    Node* node,
    std::string resultType
) {
    for (Node* member : node->children) {
        if (member->type == "Arguments") {
            continue;
        }

        if (member->type != "function_call") {
            throw std::invalid_argument("Unsupported call chain");
        }

        if (member->value == "length" && member->children.empty()) {
            if (resultType.size() < 2 ||
                resultType.compare(resultType.size() - 2, 2, "[]") != 0) {
                throw std::invalid_argument(
                    ".length requires an array, got " + resultType
                );
            }

            resultType = "int";
            continue;
        }

        auto* classSymbol = dynamic_cast<ClassSymbol*>(
            this->currentScope->getSymbol(resultType)
        );

        if (classSymbol == nullptr ||
            classSymbol->getMembersScope() == nullptr) {
            throw std::invalid_argument(
                "Not a known class type: " + resultType
            );
        }

        auto* method = dynamic_cast<FunctionSymbol*>(
            classSymbol->getMembersScope()->getLocalSymbol(member->value)
        );

        if (method == nullptr) {
            throw std::invalid_argument(
                "Unknown method '" + member->value +
                "' in class " + resultType
            );
        }

        resultType = checkFunctionCall(member, method);
    }

    return resultType;
}


void SemanticAnalysis::registerFunction(Node* node) {
    std::string name;
    std::string returnType;
    std::vector<std::string> parameterTypes;

    for (Node* member : node->children) {
        if (member->type == "Identifier") {
            name = member->value;
        }
        else if (member->type == "Return_type") {
            returnType = member->children.front()->value;
        }
        else if (member->type == "Parameters") {
            for (Node* parameter : member->children) {
                parameterTypes.push_back(
                    parameter->children.back()->value
                );
            }
        }
    }

    if (returnType != "void") {
        checkDeclaredType(returnType);
    }

    for (const std::string& parameterType : parameterTypes) {
        checkDeclaredType(parameterType);
    }

    auto function = std::make_unique<FunctionSymbol>(
        name, returnType, parameterTypes);

    this->currentScope->insert(name, function.get());
    this->symbols.push_back(std::move(function));
}

void SemanticAnalysis::registerClasses(Node* node) {
    if (node == nullptr) {
        return;
    }

    for (Node* child : node->children) {
        if (child->type == "Class") {
            auto symbol = std::make_unique<ClassSymbol>(child->value);

            ClassSymbol* classInfo = symbol.get();

            this->currentScope->insert(
                classInfo->getName(), classInfo
            );

            this->symbols.push_back(std::move(symbol));

            enterScope();
            classInfo->setMembersScope(this->currentScope);
            leaveScope();
        }
        else if (child->type == "Program" ||
                 child->type == "Block") {
            registerClasses(child);
        }
    }
}


void SemanticAnalysis::registerClassMembers(Node* node) {
    if (node == nullptr) {
        return;
    }

    for (Node* child : node->children) {
        if (child->type == "Class") {
            auto* classInfo = dynamic_cast<ClassSymbol*>(
                this->currentScope->getLocalSymbol(child->value)
            );

            if (classInfo == nullptr) {
                throw std::invalid_argument(
                    "Class was not registered: " + child->value
                );
            }
            
            Scope* previousScope = this->currentScope;
            this->currentScope = classInfo->getMembersScope();

            for (Node* member : child->children) {
                if (member->type == "function_def") {
                    registerFunction(member);
                }
                else if (member->type == "varDecl") {
                    std::string name, type;
                    bool is_volatile = false;
                    

                    // Läs bara deklarationen här.
                    // Startvärdet kontrolleras senare.
                    for (Node* part : member->children) {
                        if (part->type == "Identifier" && name.empty()) {
                            name = part->value;
                        }
                        else if (part->type == "Type") {
                            type = part->value;
                        }
                        else if (part->type == "Modifier") {
                            is_volatile = part->value == "volatile";
                        }
                    }
                    checkDeclaredType(type);

                    auto field = std::make_unique<VariableDeclaration>(
                        name, type, is_volatile
                    );

                    this->currentScope->insert(name, field.get());
                    this->symbols.push_back(std::move(field));
                }
            }

            this->currentScope = previousScope;
        }
        else if (child->type == "Program" ||
                 child->type == "Block") {
            registerClassMembers(child);
        }
    }
}


void SemanticAnalysis::checkDeclaredType(const std::string& type) {
    if (type == "int" ||
        type == "float" ||
        type == "boolean" ||
        type == "int[]" ||
        type == "float[]" ||
        type == "boolean[]") {
        return;
    }

    auto* classSymbol = dynamic_cast<ClassSymbol*>(
        this->currentScope->getSymbol(type)
    );

    if (classSymbol == nullptr) {
        throw std::invalid_argument(
            "Unknown or invalid type: " + type
        );
    }
}
