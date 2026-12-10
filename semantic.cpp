#include "semantic.hpp"
#include <algorithm>
#include <iostream>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace {
struct FunctionInfo { Node* node; };

class Analyzer {
    std::ostream& out;
    int errors = 0;
    std::unordered_map<std::string, std::unordered_map<std::string, std::string>> records;
    std::unordered_map<std::string, FunctionInfo> functions;
    std::unordered_map<std::string, std::string> global_variables;
    std::vector<std::unordered_map<std::string, std::string>> scopes;
    std::string row_record;

    void error(const std::string& message) {
        out << "semantic error: " << message << '\n';
        ++errors;
    }

    static std::string type_name(Node* node) {
        if (!node) return "<invalid>";
        if (node->kind == "table_type") return "table<" + node->value + ">";
        return node->value;
    }

    static bool is_numeric(const std::string& type) { return type == "int" || type == "float"; }
    static bool is_table(const std::string& type) { return type.rfind("table<", 0) == 0; }
    static std::string table_record(const std::string& type) {
        if (!is_table(type) || type.size() < 8) return {};
        return type.substr(6, type.size() - 7);
    }
    bool compatible(const std::string& expected, const std::string& actual) const {
        return expected == actual || (expected == "float" && actual == "int");
    }

    void validate_type(Node* node) {
        std::string name = type_name(node);
        if (is_table(name)) {
            std::string record = table_record(name);
            if (!records.count(record)) error("table type refers to undefined record '" + record + "'");
        } else if (name != "int" && name != "float" && name != "string" && name != "bool" && !records.count(name)) {
            error("undefined type '" + name + "'");
        }
    }

    bool declare(const std::string& name, const std::string& type) {
        if (scopes.empty()) scopes.emplace_back();
        if (scopes.back().count(name)) {
            error("duplicate declaration of '" + name + "' in the same scope");
            return false;
        }
        scopes.back()[name] = type;
        return true;
    }

    std::string lookup(const std::string& name) {
        for (auto scope = scopes.rbegin(); scope != scopes.rend(); ++scope) {
            auto found = scope->find(name);
            if (found != scope->end()) return found->second;
        }
        if (!row_record.empty()) {
            auto record = records.find(row_record);
            if (record != records.end()) {
                auto field = record->second.find(name);
                if (field != record->second.end()) return field->second;
            }
        }
        auto global = global_variables.find(name);
        if (global != global_variables.end()) return global->second;
        error("use of undeclared identifier '" + name + "'");
        return "<invalid>";
    }

    std::string field_type(const std::string& record, const std::string& field) {
        auto found_record = records.find(record);
        if (found_record == records.end()) {
            error("'" + record + "' is not a declared record type");
            return "<invalid>";
        }
        auto found_field = found_record->second.find(field);
        if (found_field == found_record->second.end()) {
            error("record '" + record + "' has no field '" + field + "'");
            return "<invalid>";
        }
        return found_field->second;
    }

    std::string expression(Node* node) {
        if (!node) return "<invalid>";
        if (node->kind == "int") return "int";
        if (node->kind == "float") return "float";
        if (node->kind == "string") return "string";
        if (node->kind == "bool") return "bool";
        if (node->kind == "name") return lookup(node->value);
        if (node->kind == "field") {
            std::string base = lookup(node->value);
            if (base.rfind("table<", 0) == 0) {
                error("a table has no directly accessible fields; use a row variable");
                return "<invalid>";
            }
            return field_type(base, node->children[0]->value);
        }
        if (node->kind == "record_literal") return check_record_literal(node);
        if (node->kind == "unary") {
            std::string operand = expression(node->children[0]);
            if (node->value == "!" && operand != "bool" && operand != "<invalid>") error("operator ! requires bool");
            if (node->value == "-" && !is_numeric(operand) && operand != "<invalid>") error("unary - requires a numeric operand");
            return node->value == "!" ? "bool" : operand;
        }
        if (node->kind == "binary") {
            std::string left = expression(node->children[0]);
            std::string right = expression(node->children[1]);
            const std::string& op = node->value;
            if (op == "and" || op == "or") {
                if ((left != "bool" && left != "<invalid>") || (right != "bool" && right != "<invalid>")) error("logical operators require bool operands");
                return "bool";
            }
            if (op == "==" || op == "!=") {
                if (left != "<invalid>" && right != "<invalid>" && !compatible(left, right) && !compatible(right, left)) error("equality operands have incompatible types '" + left + "' and '" + right + "'");
                return "bool";
            }
            if (op == "<" || op == ">" || op == "<=" || op == ">=") {
                bool numeric = is_numeric(left) && is_numeric(right);
                bool strings = left == "string" && right == "string";
                if (!numeric && !strings && left != "<invalid>" && right != "<invalid>") error("ordered comparison requires two numeric values or two strings");
                return "bool";
            }
            if (!is_numeric(left) || !is_numeric(right)) {
                if (left != "<invalid>" && right != "<invalid>") error("arithmetic operators require numeric operands");
                return "<invalid>";
            }
            return left == "float" || right == "float" ? "float" : "int";
        }
        error("unsupported expression node '" + node->kind + "'");
        return "<invalid>";
    }

    std::string check_record_literal(Node* node) {
        auto record = records.find(node->value);
        if (record == records.end()) {
            error("literal uses undefined record '" + node->value + "'");
            for (Node* item : node->children[0]->children) expression(item->children[0]);
            return node->value;
        }
        std::unordered_set<std::string> seen;
        for (Node* item : node->children[0]->children) {
            const std::string& name = item->value;
            auto field = record->second.find(name);
            if (!seen.insert(name).second) error("field '" + name + "' appears more than once in record literal");
            if (field == record->second.end()) {
                error("record '" + node->value + "' has no field '" + name + "'");
                expression(item->children[0]);
            } else {
                std::string actual = expression(item->children[0]);
                if (!compatible(field->second, actual) && actual != "<invalid>") error("field '" + name + "' expects '" + field->second + "' but got '" + actual + "'");
            }
        }
        for (const auto& field : record->second) if (!seen.count(field.first)) error("record literal is missing field '" + field.first + "'");
        return node->value;
    }

    void check_select(Node* query) {
        std::string table_type_name = lookup(query->value);
        std::string record = table_record(table_type_name);
        if (!is_table(table_type_name)) error("'" + query->value + "' is not a table");
        for (Node* field : query->children[0]->children) field_type(record, field->value);
        if (query->kind == "select_where") {
            std::string previous = row_record;
            row_record = record;
            std::string condition = expression(query->children[1]);
            if (condition != "bool" && condition != "<invalid>") error("where condition must have type bool");
            row_record = previous;
        }
    }

    void check_statement(Node* stmt) {
        if (stmt->kind == "assign") {
            std::string target = lookup(stmt->value);
            std::string value = expression(stmt->children[0]);
            if (!compatible(target, value) && target != "<invalid>" && value != "<invalid>") error("cannot assign '" + value + "' to '" + target + "'");
        } else if (stmt->kind == "field_assign") {
            std::string base = lookup(stmt->value);
            std::string expected = field_type(base, stmt->children[0]->value);
            std::string actual = expression(stmt->children[1]);
            if (!compatible(expected, actual) && expected != "<invalid>" && actual != "<invalid>") error("cannot assign '" + actual + "' to field of type '" + expected + "'");
        } else if (stmt->kind == "print") {
            expression(stmt->children[0]);
        } else if (stmt->kind == "show") {
            std::string type = lookup(stmt->value);
            if (!is_table(type)) error("Show expects a table, got '" + type + "'");
        } else if (stmt->kind == "call") {
            auto fn = functions.find(stmt->value);
            if (fn == functions.end()) error("call to undefined function '" + stmt->value + "'");
            else {
                Node* params = fn->second.node->children[0];
                Node* args = stmt->children[0];
                if (params->children.size() != args->children.size()) error("function '" + stmt->value + "' expects " + std::to_string(params->children.size()) + " arguments");
                size_t count = std::min(params->children.size(), args->children.size());
                for (size_t i = 0; i < count; ++i) {
                    std::string expected = type_name(params->children[i]->children[0]);
                    std::string actual = expression(args->children[i]);
                    if (!compatible(expected, actual) && expected != "<invalid>" && actual != "<invalid>") error("argument " + std::to_string(i + 1) + " of '" + stmt->value + "' expects '" + expected + "' but got '" + actual + "'");
                }
                for (size_t i = count; i < args->children.size(); ++i) expression(args->children[i]);
            }
        } else if (stmt->kind == "if" || stmt->kind == "if_else") {
            std::string condition = expression(stmt->children[0]);
            if (condition != "bool" && condition != "<invalid>") error("if condition must have type bool");
            check_block(stmt->children[1]);
            if (stmt->kind == "if_else") check_block(stmt->children[2]);
        } else if (stmt->kind == "foreach") {
            std::string table = lookup(stmt->children[0]->value);
            if (!is_table(table)) error("foreach source '" + stmt->children[0]->value + "' is not a table");
            std::string record = table_record(table);
            scopes.emplace_back();
            declare(stmt->value, record);
            check_block(stmt->children[1]);
            scopes.pop_back();
        } else if (stmt->kind == "insert") {
            std::string type = lookup(stmt->value);
            if (!is_table(type)) error("insert target '" + stmt->value + "' is not a table");
            std::string actual = expression(stmt->children[0]);
            if (is_table(type) && table_record(type) != actual) error("insert record type '" + actual + "' does not match table type '" + type + "'");
        } else if (stmt->kind == "update" || stmt->kind == "update_where") {
            std::string type = lookup(stmt->value);
            if (!is_table(type)) error("update target '" + stmt->value + "' is not a table");
            std::string previous = row_record;
            row_record = table_record(type);
            for (Node* update : stmt->children[0]->children) {
                std::string expected = field_type(row_record, update->value);
                std::string actual = expression(update->children[0]);
                if (!compatible(expected, actual) && expected != "<invalid>" && actual != "<invalid>") error("update value for '" + update->value + "' has incompatible type");
            }
            if (stmt->kind == "update_where") {
                std::string condition = expression(stmt->children[1]);
                if (condition != "bool" && condition != "<invalid>") error("where condition must have type bool");
            }
            row_record = previous;
        } else if (stmt->kind == "delete" || stmt->kind == "delete_where") {
            std::string type = lookup(stmt->value);
            if (!is_table(type)) error("delete target '" + stmt->value + "' is not a table");
            if (stmt->kind == "delete_where") {
                std::string previous = row_record;
                row_record = table_record(type);
                std::string condition = expression(stmt->children[0]);
                if (condition != "bool" && condition != "<invalid>") error("where condition must have type bool");
                row_record = previous;
            }
        } else if (stmt->kind == "select" || stmt->kind == "select_where") {
            check_select(stmt);
        } else if (stmt->kind == "select_assign") {
            std::string destination = lookup(stmt->value);
            Node* query = stmt->children[0];
            check_select(query);
            std::string source = lookup(query->value);
            if (!is_table(destination)) error("select assignment target '" + stmt->value + "' is not a table");
            else if (!is_table(source) || destination != source) error("select result type '" + source + "' does not match destination type '" + destination + "'");
        }
    }

    void check_block(Node* block) {
        scopes.emplace_back();
        for (Node* stmt : block->children[1]->children) check_statement(stmt);
        scopes.pop_back();
    }

    void check_body(Node* body, Node* params = nullptr) {
        scopes.emplace_back();
        if (params) for (Node* param : params->children) {
            validate_type(param->children[0]);
            declare(param->value, type_name(param->children[0]));
        }
        for (Node* declaration : body->children[0]->children) {
            Node* declared_type = declaration->children[0];
            validate_type(declared_type);
            std::string type = type_name(declared_type);
            bool added = declare(declaration->value, type);
            if (declaration->children.size() > 1) {
                std::string actual = expression(declaration->children[1]);
                if (added && !compatible(type, actual) && actual != "<invalid>") error("initializer for '" + declaration->value + "' expects '" + type + "' but got '" + actual + "'");
            }
        }
        for (Node* stmt : body->children[1]->children) check_statement(stmt);
        scopes.pop_back();
    }

public:
    explicit Analyzer(std::ostream& output) : out(output) {}

    bool run(Node* program) {
        Node* globals = program->children[0];
        for (Node* item : globals->children) {
            if (item->kind == "record") {
                if (records.count(item->value)) error("duplicate record definition '" + item->value + "'");
                else records[item->value] = {};
            } else if (item->kind == "function") {
                if (functions.count(item->value)) error("duplicate function definition '" + item->value + "'");
                else functions[item->value] = {item};
            } else if (item->kind == "declaration") {
                if (global_variables.count(item->value) || functions.count(item->value) || records.count(item->value)) error("duplicate global name '" + item->value + "'");
                else global_variables[item->value] = type_name(item->children[0]);
            }
        }
        for (const auto& record : records) {
            if (functions.count(record.first) || global_variables.count(record.first)) error("global name '" + record.first + "' is declared more than once");
        }
        for (const auto& function : functions) {
            if (global_variables.count(function.first)) error("global name '" + function.first + "' is declared more than once");
        }
        std::unordered_set<std::string> loaded_records;
        for (Node* item : globals->children) if (item->kind == "record" && records.count(item->value) && loaded_records.insert(item->value).second) {
            auto& fields = records[item->value];
            for (Node* field : item->children[0]->children) {
                validate_type(field->children[0]);
                if (fields.count(field->value)) error("duplicate field '" + field->value + "' in record '" + item->value + "'");
                else fields[field->value] = type_name(field->children[0]);
            }
        }
        scopes.emplace_back();
        for (Node* item : globals->children) if (item->kind == "declaration") {
            validate_type(item->children[0]);
            if (item->children.size() > 1) {
                std::string actual = expression(item->children[1]);
                std::string expected = type_name(item->children[0]);
                if (!compatible(expected, actual) && actual != "<invalid>") error("initializer for global '" + item->value + "' expects '" + expected + "' but got '" + actual + "'");
            }
        }
        scopes.pop_back();
        for (Node* item : globals->children) if (item->kind == "function" && functions[item->value].node == item) {
            if (item->children.size() > 2 && item->children[2]->value != "void") validate_type(item->children[2]);
            check_body(item->children[1], item->children[0]);
        }
        check_body(program->children[1]->children[0]);
        if (errors == 0) out << "Semantic analysis passed.\n";
        else out << errors << " semantic error(s).\n";
        return errors == 0;
    }
};
}

bool analyze_program(Node* program, std::ostream& output) {
    return Analyzer(output).run(program);
}
