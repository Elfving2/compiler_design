#include "function.h"

FunctionSymbol::FunctionSymbol(
    const std::string& name,
    const std::string& returnType,
    const std::vector<std::string>& parameterTypes
) : Symbol(name) {
    this->returnType = returnType;
    this->parameterTypes = parameterTypes;
}

