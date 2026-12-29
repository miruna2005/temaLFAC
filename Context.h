#pragma once
#include <map>
#include <string>
#include "Value.h"

class SymbolTable;
class Context {
public:
    SymbolTable* currentScope=nullptr;
    Value* currentRow=nullptr;
    std::map<std::string, Value> vars;

};