#include "AST.h"
#include "Value.h"
#include "Context.h"
#include <iostream>
#include <stdexcept>

Value ASTNode::eval(Context& ctx) const {
    if(kind ==NodeKind::Const){
        if(type==ExprType::Int) return Value::makeInt(std::stoi(label));
        if(type==ExprType::Float) return Value::makeFloat(std::stof(label));
        if(type==ExprType::String) return Value::makeString(label);
        if(type==ExprType::Bool) return Value::makeBool(label=="true");
    }
    if(kind==NodeKind::Other){
        if(type==ExprType::Int) return Value::makeInt(0);
        if(type==ExprType::Float) return Value::makeFloat(0.0f);
        if(type==ExprType::String) return Value::makeString("");
        if(type==ExprType::Bool) return Value::makeBool(false);
        return Value();
    }
    if(kind==NodeKind::Id){
        if(ctx.currentRow && ctx.currentRow->recordVal.count(label)){
            return ctx.currentRow->recordVal.at(label);
        }
        if(ctx.vars.count(label)){
            return ctx.vars.at(label);
        }
        return Value();
    }
    if(kind==NodeKind::Field){
        size_t dot=label.find('.');
        std::string recName=label.substr(0, dot);
        std::string fieldName=label.substr(dot+1);
        if(ctx.vars.count(recName)){
            auto& rec=ctx.vars.at(recName).recordVal;
            if(rec.count(fieldName)) return rec.at(fieldName);
        }
        return Value();
    }
    if(kind==NodeKind::Op){
        if(children.size()==1){
            Value v=children[0]->eval(ctx);
            if(label=="!") return Value::makeBool(!v.boolVal);
            if(label=="-"){
                if(v.type==ExprType::Int) return Value::makeInt(-v.intVal);
                if(v.type==ExprType::Float) return Value::makeFloat(-v.floatVal);
            }
        }
        if(children.size()==2){
            Value l=children[0]->eval(ctx);
            Value r=children[1]->eval(ctx);

            if(label=="+"){
                if(l.type==ExprType::Int) return Value::makeInt(l.intVal+r.intVal);
                if(l.type==ExprType::Float) return Value::makeFloat(l.floatVal+r.floatVal);
                if(l.type==ExprType::String) return Value::makeString(l.strVal+r.strVal);
            }
            if(label=="-"){
                if(l.type==ExprType::Int) return Value::makeInt(l.intVal-r.intVal);
                return Value::makeFloat(l.floatVal-r.floatVal);
            }
            if(label=="*"){
                if(l.type==ExprType::Int) return Value::makeInt(l.intVal*r.intVal);
                return Value::makeFloat(l.floatVal*r.floatVal);
            }
            if(label=="/"){
                if(l.type==ExprType::Int){
                    if(r.intVal==0) throw std::runtime_error("Division by zero");
                    return Value::makeInt(l.intVal/r.intVal);
                }
                return Value::makeFloat(l.floatVal/r.floatVal);
            }
            if(label=="%"){
                if(r.intVal==0) throw std::runtime_error("Modulo by zero");
                return Value::makeInt(l.intVal%r.intVal);
            }
            if(label=="=="){
                if(l.type==ExprType::Int) return Value::makeBool(l.intVal==r.intVal);
                if(l.type==ExprType::Float) return Value::makeBool(l.floatVal==r.floatVal);
                if(l.type==ExprType::String) return Value::makeBool(l.strVal==r.strVal);
                if(l.type==ExprType::Bool) return Value::makeBool(l.boolVal==r.boolVal);
            }
            if(label=="=="){
                if(l.type==ExprType::Int) return Value::makeBool(l.intVal!=r.intVal);
                if(l.type==ExprType::Float) return Value::makeBool(l.floatVal!=r.floatVal);
                if(l.type==ExprType::String) return Value::makeBool(l.strVal!=r.strVal);
                if(l.type==ExprType::Bool) return Value::makeBool(l.boolVal!=r.boolVal);
            }
            if(label=="<"){
                if(l.type==ExprType::Int) return Value::makeBool(l.intVal<r.intVal);
                return Value::makeBool(l.floatVal<r.floatVal);
            }
            if(label==">"){
                if(l.type==ExprType::Int) return Value::makeBool(l.intVal>r.intVal);
                return Value::makeBool(l.floatVal>r.floatVal);
            }
            if(label=="<="){
                if(l.type==ExprType::Int) return Value::makeBool(l.intVal<=r.intVal);
                return Value::makeBool(l.floatVal<=r.floatVal);
            }
            if(label==">="){
                if(l.type==ExprType::Int) return Value::makeBool(l.intVal>=r.intVal);
                return Value::makeBool(l.floatVal>=r.floatVal);
            }
            if(label=="&&") return Value::makeBool(l.boolVal && r.boolVal);
            if(label=="||") return Value::makeBool(l.boolVal || r.boolVal);
        }
    }
    if(kind==NodeKind::Assign && children.size()==2){
        Value val=children[1]->eval(ctx);
        ctx.vars[children[0]->label]=val;
        return val;
    }
    if(kind==NodeKind::Print && children.size()==1){
        Value v=children[0]->eval(ctx);
        if(v.type==ExprType::Int)std::cout<<v.intVal<<std::endl;
        else if (v.type==ExprType::Float)std::cout<<v.floatVal<<std::endl;
        else if (v.type==ExprType::String)std::cout<<v.strVal<<std::endl;
        else if (v.type==ExprType::Bool)std::cout<<(v.boolVal ? "true" : "false")<<std::endl;
        return v;
    }
    if (kind==NodeKind::RecordLit){
        std::map<std::string, Value> rec;
        for(ASTNode* child : children){
            if(child && child -> kind == NodeKind::Assign && child->children.size()==1){
                rec[child->label]=child->children[0]->eval(ctx);
            }
        }
        return Value::makeRecord(rec);
    }
    if(kind==NodeKind::Show && children.size()==1){
        std::string tName=children[0]->label;
        if(!ctx.vars.count(tName)) return Value();
        const auto& rows=ctx.vars.at(tName).tableVal;
        if(rows.empty()){
            std::cout<<tName<<"(empty)\n";
            return Value();
        }
        for(const auto& [k,_] : rows[0].recordVal) {
            std::cout<< k << "\t";
        }
        std::cout<<"\n";
        for(const auto& row : rows) {
            for(const auto& [_, v] : row.recordVal){
                if(v.type==ExprType::Int) std::cout<<v.intVal<<"\t";
                else if (v.type==ExprType::Float) std::cout<<v.floatVal<<"\t";
                else if (v.type==ExprType::String) std::cout<<v.strVal<<"\t";
                else if (v.type==ExprType::Bool) std::cout<<(v.boolVal ? "true" : "false") <<"\t";
            }
            std::cout<<"\n";
        }
        return ctx.vars.at(tName);
    }
    if(kind ==NodeKind::Insert && children.size()==2){
        std::string tName=children[0]->label;
        Value row =children[1]->eval(ctx);
        if(!ctx.vars.count(tName)){
            ctx.vars[tName]=Value::makeTable({});
        }
        ctx.vars[tName].tableVal.push_back(row);
        return row;
    }

    if(kind==NodeKind::Delete && !children.empty()){
        std::string tName=children[0]->label;
        if(!ctx.vars.count(tName)) return Value();
        auto& rows=ctx.vars[tName].tableVal;
        ASTNode* cond=(children.size()==2) ? children[1] : nullptr;
        std::vector<Value> kept;
        for(auto& row:rows){
            Value* prev= ctx.currentRow;
            ctx.currentRow=&row;
            bool match= cond ? cond->eval(ctx).boolVal : true;
            ctx.currentRow=prev;
            if(!match) kept.push_back(row);
        }
        rows=kept;
        return ctx.vars[tName];
    }
    if(kind==NodeKind::Update && !children.empty()){
        std::string tName=children[0]->label;
        if(!ctx.vars.count(tName)) return Value();
        auto& rows =ctx.vars[tName].tableVal;
        size_t startIdx=1;
        ASTNode* cond=nullptr;
        if(children.size()>1 && children[1]->kind != NodeKind::Assign) {
            cond=children[1];
            startIdx=2;
        }
        for (auto& row : rows){
            Value* prev =ctx.currentRow;
            ctx.currentRow=&row;
            bool match=cond ? cond->eval(ctx).boolVal : true;
            if(match){
                for(size_t i=startIdx; i<children.size(); ++i){
                    ASTNode* assign=children[i];
                    if(assign->kind==NodeKind::Assign && assign->children.size()==1){
                        row.recordVal[assign->label]=assign->children[0]->eval(ctx);
                    }
                }

            }
            ctx.currentRow=prev;
        }
        return ctx.vars[tName];
    }
    if(kind==NodeKind::Select && !children.empty()){
        std::string tName=children[0]->label;
        if(!ctx.vars.count(tName)) return Value::makeTable({});
        auto& rows=ctx.vars[tName].tableVal;
        size_t startIdx=1;
        ASTNode* cond=nullptr;
        if(children.size()>1 && children[1]->kind!=NodeKind::Id) {
            cond=children[1];
            startIdx=2;
        }
        std::vector<Value> result;
        for(auto& row : rows){
            Value* prev=ctx.currentRow;
            ctx.currentRow=&row;
            bool match= cond ? cond->eval(ctx).boolVal : true;
            if(match){
                std::map<std::string, Value> projected;
                for (size_t i= startIdx; i<children.size(); ++i){
                    std::string f = children[i]->label;
                    if(row.recordVal.count(f)) projected[f]=row.recordVal.at(f);
                }
                result.push_back(Value::makeRecord(projected));
            }
            ctx.currentRow=prev;
        }
        return Value::makeTable(result);
    }

    return Value();
}