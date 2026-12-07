#pragma once
#include "string"
#include "iostream"
#include "stdexcept"
/*
    This class represents a variable declaration in the abstract syntax tree (AST).
    It contains information about the variable's type, value, and whether the value is mutable or not (c++ const).

    if statement that checks if the type is valid with the value. For example
    volatile result1 : float := 2.5
    volatile result2 : int := 3
    volatile result3 : boolean := true
    volatile result4 : boolean := false

    are all valid but 

    volatile result5 : float := true
    volatile result6 : int := false
    are invalid and should throw some type of error.
        
    TODO: 
    Add some type of settor for value and throw some type of error and if possible show line

*/
#include "symbol.h"

struct VariableDeclaration : public Symbol {
    private:
        std::string type;
        bool is_volatile;
    public:
        // without starting values.
        VariableDeclaration(
            const std::string& name,
            const std::string& type,
            bool is_volatile
        );

        VariableDeclaration();

    // with starting values.
        VariableDeclaration(
            const std::string& name,
            const std::string& type,
            bool is_volatile,
            const std::string& initializerType
        );

        const std::string& getType() const { return type; }
        bool isVolatile() const { return is_volatile; }
};