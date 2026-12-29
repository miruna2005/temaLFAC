#pragma once
#include <string>
#include <vector>

enum class ExprType { Int, Float, String, Bool, Record, Table, None};
enum class NodeKind { Const, 
    Id, 
    Field,
    Op,
    Assign,
    RecordLit,
    Print,
    Show,
    Insert,
    Update,
    Delete,
    Select,
    Other
};
class Value;
class Context;
class ASTNode{
    public: 
    ExprType type;
    NodeKind kind;
    std::string label;
    std::vector<ASTNode*> children;
    ASTNode(ExprType t, NodeKind k, std::string l, std::vector<ASTNode*> c={})
        : type(t), kind(k), label(l), children(c) {}
    ~ASTNode(){
        for (ASTNode* child : children){
            delete child;
        }
    }
    Value eval(Context& ctx) const;
};