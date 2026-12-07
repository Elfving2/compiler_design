#include "scope.h"

Scope::Scope() {
    this->parent = nullptr;
}

Scope::Scope(Scope * parent) {
    this->parent = parent;
}

// Change this later so it dosent leak memory.
Scope::~Scope() = default;

void Scope::insert(const std::string& name, Symbol* symbol) {
    if (!this->symbols.emplace(name, symbol).second) {
        throw std::invalid_argument(
            "Already declared in this scope: " + name
        );
    }
}

bool Scope::lookup(const std::string& name) {
    Symbol* symbol = this->getSymbol(name);
    return symbol != nullptr;
}

Symbol * Scope::getLocalSymbol(const std::string& name) {
    auto found = this->symbols.find(name);

    if (found != this->symbols.end()) {
        return found->second;
    }

    return nullptr;
}

Symbol* Scope::getSymbol(const std::string& name) {
    Symbol* symbol = this->getLocalSymbol(name);

    if (symbol != nullptr) {
        return symbol;
    }

    if (this->parent != nullptr) {
        return this->parent->getSymbol(name);
    }

    return nullptr;
}


