#pragma once
#include "iostream"
#include "unordered_map"
#include "vector"
#include "string"
#include "./type/symbol.h"
#include "stdexcept"

class Scope {
    private:
        std::unordered_map<std::string, Symbol*> symbols;
        Scope * parent;
        std::vector<Scope*> children;

    public:
        Scope();
        Scope(Scope * parent); 
        ~Scope();
        bool lookup(const std::string& name);
        void insert(const std::string & name, Symbol* symbol);
        Symbol* getSymbol(const std::string& name);
        Scope * getParent() const { return parent; }
        Symbol * getLocalSymbol(const std::string& name);
};

