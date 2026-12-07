#pragma once
#include "symbol.h"
#include "string"
#include "vector"

struct FunctionSymbol : public Symbol {
    private:
        std::string returnType;
        std::vector<std::string> parameterTypes;
    public:
        FunctionSymbol(
            const std::string& name,
            const std::string& returnType,
            const std::vector<std::string>& parameterTypes
        );

        const std::string& getReturnType() const { return returnType; }
        const std::vector<std::string>& getParameterTypes() const { return this->parameterTypes; }
        
        
}; 