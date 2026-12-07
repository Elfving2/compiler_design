#pragma once
#include "string"
#include "symbol.h"
#include "../scope.h"

struct ClassSymbol : public Symbol {
    private:
        Scope * membersScope;
    
    public:
        ClassSymbol(const std::string& name) : Symbol(name) {
            this->membersScope = nullptr;
        }
        void setMembersScope(Scope * scope) { this->membersScope = scope; }
        Scope * getMembersScope() const { return this->membersScope; }

};