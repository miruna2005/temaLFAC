#pragma once
#include <string>
#include <vector>
#include <map>
#include "AST.h"

class Value {
    public:
        ExprType type=ExprType::None;
        int intVal=0;
        float floatVal=0.0f;
        std::string strVal;
        bool boolVal=false;
        std::map<std::string, Value> recordVal;
        std::vector<Value> tableVal;

        Value()=default;
        static Value makeInt(int v) {Value r; r.type=ExprType::Int; r.intVal=v; return r;}
        static Value makeFloat(float v) {Value r; r.type=ExprType::Float; r.floatVal=v;return r ;}
        static Value makeString(const std::string& v) {Value r; r.type=ExprType::String; r.strVal=v; return r;}
        static Value makeBool(bool v) {Value r; r.type=ExprType::Bool; r.boolVal=v;return r;}
        static Value makeRecord(const std::map<std::string, Value>& v) {Value r; r.type=ExprType::Record; r.recordVal=v; return r;}
        static Value makeTable(const std::vector<Value>& v) {Value r; r.type=ExprType::Table;r.tableVal=v; return r;}

};