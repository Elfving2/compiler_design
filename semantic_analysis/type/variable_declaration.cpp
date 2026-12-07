#include "variable_declaration.h"

VariableDeclaration::VariableDeclaration(
    const std::string& name,
    const std::string& type,
    bool is_volatile
    ) : Symbol(name) {
        
        this->type = type;
        this->is_volatile = is_volatile;
    }


VariableDeclaration::VariableDeclaration() : Symbol("") {
        this->is_volatile = false;
}
VariableDeclaration::VariableDeclaration(
    const std::string& name,
    const std::string& type,
    bool is_volatile,
    const std::string& initializerType
    ) : Symbol(name) {
    
        this->type = type;
        this->is_volatile = is_volatile;
        // Check if the initializer type matches the variable type
        if (type != initializerType) {
            throw std::invalid_argument(
                "Type mismatch for '" + name +
                "': expected " + type +
                ", got " + initializerType
        );
}
    }

