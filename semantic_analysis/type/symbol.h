#pragma once
#include "string"

/*
    Parent class for all symbols in the symbol table.
*/
struct Symbol {
    private:
        std::string name;
    public:
        Symbol(const std::string& name) : name(name) {}
        std::string getName() const { return name; }
        virtual ~Symbol() = default;

};