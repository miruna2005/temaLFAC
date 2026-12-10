#include "runtime.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iomanip>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <variant>
#include <vector>

namespace {
struct RecordData;
struct TableData;

struct Value {
    using Data = std::variant<std::monostate, std::int64_t, double, bool, std::string,
                              std::shared_ptr<RecordData>, std::shared_ptr<TableData>>;
    Data data;
    Value() = default;
    template <class T> Value(T value) : data(std::move(value)) {}
};

struct RecordData {
    std::string type;
    std::unordered_map<std::string, Value> fields;
};

struct TableData {
    std::string record_type;
    std::vector<std::string> columns;
    std::vector<std::shared_ptr<RecordData>> rows;
};

class Runtime {
    struct FieldInfo { std::string name; Node* type; };
    Node* program;
    std::ostream& out;
    std::unordered_map<std::string, std::vector<FieldInfo>> schemas;
    std::unordered_map<std::string, Node*> functions;
    std::unordered_map<std::string, Value> globals;
    std::vector<std::unordered_map<std::string, Value>> scopes;
    std::shared_ptr<RecordData> row;
    int call_depth = 0;

    static std::string type_name(Node* type) {
        if (type->kind == "table_type") return "table<" + type->value + ">";
        return type->value;
    }

    static std::string decode_string(const std::string& raw) {
        std::string result;
        for (size_t i = 1; i + 1 < raw.size(); ++i) {
            if (raw[i] == '\\' && i + 2 < raw.size()) {
                char escaped = raw[++i];
                if (escaped == 'n') result.push_back('\n');
                else if (escaped == 't') result.push_back('\t');
                else if (escaped == 'r') result.push_back('\r');
                else result.push_back(escaped);
            } else result.push_back(raw[i]);
        }
        return result;
    }

    std::shared_ptr<RecordData> make_record(const std::string& type, int depth = 0) {
        if (depth > 32) throw std::runtime_error("record nesting exceeds 32 levels");
        auto found = schemas.find(type);
        if (found == schemas.end()) throw std::runtime_error("unknown record type '" + type + "'");
        auto record = std::make_shared<RecordData>();
        record->type = type;
        for (const FieldInfo& field : found->second) record->fields[field.name] = default_value(field.type, depth + 1);
        return record;
    }

    Value default_value(Node* type, int depth = 0) {
        std::string name = type_name(type);
        if (name == "int") return Value(std::int64_t{0});
        if (name == "float") return Value(0.0);
        if (name == "bool") return Value(false);
        if (name == "string") return Value(std::string{});
        if (type->kind == "table_type") {
            auto table = std::make_shared<TableData>();
            table->record_type = type->value;
            auto schema = schemas.find(type->value);
            if (schema != schemas.end()) for (const FieldInfo& field : schema->second) table->columns.push_back(field.name);
            return Value(table);
        }
        return Value(make_record(name, depth));
    }

    Value clone(const Value& value) {
        if (auto record = std::get_if<std::shared_ptr<RecordData>>(&value.data)) {
            if (!*record) return Value(std::shared_ptr<RecordData>{});
            auto copied = make_record((*record)->type);
            for (const auto& field : (*record)->fields) copied->fields[field.first] = clone(field.second);
            return Value(copied);
        }
        if (auto table = std::get_if<std::shared_ptr<TableData>>(&value.data)) {
            if (!*table) return Value(std::shared_ptr<TableData>{});
            auto copied = std::make_shared<TableData>();
            copied->record_type = (*table)->record_type;
            copied->columns = (*table)->columns;
            for (const auto& item : (*table)->rows) {
                auto row_copy = make_record(item->type);
                for (const auto& field : item->fields) row_copy->fields[field.first] = clone(field.second);
                copied->rows.push_back(row_copy);
            }
            return Value(copied);
        }
        return value;
    }

    Value* find_local(const std::string& name) {
        for (auto scope = scopes.rbegin(); scope != scopes.rend(); ++scope) {
            auto found = scope->find(name);
            if (found != scope->end()) return &found->second;
        }
        return nullptr;
    }

    Value* find(const std::string& name) {
        if (Value* local = find_local(name)) return local;
        auto global = globals.find(name);
        return global == globals.end() ? nullptr : &global->second;
    }

    Value& lookup(const std::string& name) {
        if (Value* value = find_local(name)) return *value;
        if (row) {
            auto found = row->fields.find(name);
            if (found != row->fields.end()) return found->second;
        }
        auto global = globals.find(name);
        if (global != globals.end()) return global->second;
        throw std::runtime_error("unknown identifier '" + name + "'");
    }

    static double number(const Value& value) {
        if (auto integer = std::get_if<std::int64_t>(&value.data)) return static_cast<double>(*integer);
        if (auto real = std::get_if<double>(&value.data)) return *real;
        throw std::runtime_error("numeric value expected");
    }

    static bool truth(const Value& value) {
        if (auto boolean = std::get_if<bool>(&value.data)) return *boolean;
        throw std::runtime_error("boolean value expected");
    }

    static std::string display(const Value& value) {
        if (std::holds_alternative<std::monostate>(value.data)) return "null";
        if (auto integer = std::get_if<std::int64_t>(&value.data)) return std::to_string(*integer);
        if (auto real = std::get_if<double>(&value.data)) {
            std::ostringstream stream;
            stream << std::setprecision(12) << *real;
            return stream.str();
        }
        if (auto boolean = std::get_if<bool>(&value.data)) return *boolean ? "true" : "false";
        if (auto string = std::get_if<std::string>(&value.data)) return *string;
        if (auto record = std::get_if<std::shared_ptr<RecordData>>(&value.data)) return (*record)->type + " record";
        if (auto table = std::get_if<std::shared_ptr<TableData>>(&value.data)) return "table<" + (*table)->record_type + ">(" + std::to_string((*table)->rows.size()) + " rows)";
        return "null";
    }

    static bool equal(const Value& left, const Value& right) {
        if (left.data.index() != right.data.index()) {
            if ((std::holds_alternative<std::int64_t>(left.data) || std::holds_alternative<double>(left.data)) &&
                (std::holds_alternative<std::int64_t>(right.data) || std::holds_alternative<double>(right.data))) return number(left) == number(right);
            return false;
        }
        if (auto integer = std::get_if<std::int64_t>(&left.data)) return *integer == std::get<std::int64_t>(right.data);
        if (auto real = std::get_if<double>(&left.data)) return *real == std::get<double>(right.data);
        if (auto boolean = std::get_if<bool>(&left.data)) return *boolean == std::get<bool>(right.data);
        if (auto string = std::get_if<std::string>(&left.data)) return *string == std::get<std::string>(right.data);
        if (auto a = std::get_if<std::shared_ptr<RecordData>>(&left.data)) {
            auto b = std::get<std::shared_ptr<RecordData>>(right.data);
            if ((*a)->type != b->type || (*a)->fields.size() != b->fields.size()) return false;
            for (const auto& field : (*a)->fields) {
                auto other = b->fields.find(field.first);
                if (other == b->fields.end() || !equal(field.second, other->second)) return false;
            }
            return true;
        }
        if (auto a = std::get_if<std::shared_ptr<TableData>>(&left.data)) {
            auto b = std::get<std::shared_ptr<TableData>>(right.data);
            if ((*a)->record_type != b->record_type || (*a)->rows.size() != b->rows.size()) return false;
            for (size_t i = 0; i < (*a)->rows.size(); ++i) {
                if (!equal(Value((*a)->rows[i]), Value(b->rows[i]))) return false;
            }
            return true;
        }
        return true;
    }

    Value eval(Node* node) {
        if (node->kind == "int") return Value(static_cast<std::int64_t>(std::stoll(node->value)));
        if (node->kind == "float") return Value(std::stod(node->value));
        if (node->kind == "string") return Value(decode_string(node->value));
        if (node->kind == "bool") return Value(node->value == "true");
        if (node->kind == "name") return lookup(node->value);
        if (node->kind == "field") {
            Value& base = lookup(node->value);
            auto record = std::get_if<std::shared_ptr<RecordData>>(&base.data);
            if (!record || !*record) throw std::runtime_error("field access requires a record");
            auto field = (*record)->fields.find(node->children[0]->value);
            if (field == (*record)->fields.end()) throw std::runtime_error("record has no field '" + node->children[0]->value + "'");
            return field->second;
        }
        if (node->kind == "record_literal") {
            auto record = make_record(node->value);
            for (Node* item : node->children[0]->children) record->fields[item->value] = eval(item->children[0]);
            return Value(record);
        }
        if (node->kind == "unary") {
            Value operand = eval(node->children[0]);
            if (node->value == "!") return Value(!truth(operand));
            if (auto integer = std::get_if<std::int64_t>(&operand.data)) return Value(-*integer);
            return Value(-number(operand));
        }
        if (node->kind == "binary") {
            Value left = eval(node->children[0]);
            if (node->value == "and" && !truth(left)) return Value(false);
            if (node->value == "or" && truth(left)) return Value(true);
            Value right = eval(node->children[1]);
            const std::string& op = node->value;
            if (op == "and") return Value(truth(left) && truth(right));
            if (op == "or") return Value(truth(left) || truth(right));
            if (op == "==") return Value(equal(left, right));
            if (op == "!=") return Value(!equal(left, right));
            if (op == "+" || op == "-" || op == "*" || op == "/" || op == "%") {
                bool integers = std::holds_alternative<std::int64_t>(left.data) && std::holds_alternative<std::int64_t>(right.data);
                double a = number(left), b = number(right);
                if ((op == "/" || op == "%") && b == 0) throw std::runtime_error("division by zero");
                if (integers) {
                    auto x = std::get<std::int64_t>(left.data), y = std::get<std::int64_t>(right.data);
                    if (op == "+") return Value(x + y);
                    if (op == "-") return Value(x - y);
                    if (op == "*") return Value(x * y);
                    if (op == "/") return Value(x / y);
                    return Value(x % y);
                }
                if (op == "+") return Value(a + b);
                if (op == "-") return Value(a - b);
                if (op == "*") return Value(a * b);
                if (op == "/") return Value(a / b);
                return Value(std::fmod(a, b));
            }
            if (auto a = std::get_if<std::string>(&left.data)) {
                auto b = std::get_if<std::string>(&right.data);
                if (!b) throw std::runtime_error("comparison operands have incompatible types");
                if (op == "<") return Value(*a < *b);
                if (op == ">") return Value(*a > *b);
                if (op == "<=") return Value(*a <= *b);
                if (op == ">=") return Value(*a >= *b);
            }
            double a = number(left), b = number(right);
            if (op == "<") return Value(a < b);
            if (op == ">") return Value(a > b);
            if (op == "<=") return Value(a <= b);
            if (op == ">=") return Value(a >= b);
        }
        throw std::runtime_error("unsupported expression node '" + node->kind + "'");
    }

    void initialize_declarations(Node* declarations, std::unordered_map<std::string, Value>& target) {
        for (Node* declaration : declarations->children) target[declaration->value] = default_value(declaration->children[0]);
        for (Node* declaration : declarations->children) if (declaration->children.size() > 1) {
            target[declaration->value] = clone(eval(declaration->children[1]));
        }
    }

    void initialize_locals(Node* declarations) {
        auto& current = scopes.back();
        for (Node* declaration : declarations->children) current[declaration->value] = default_value(declaration->children[0]);
        for (Node* declaration : declarations->children) if (declaration->children.size() > 1) {
            current[declaration->value] = clone(eval(declaration->children[1]));
        }
    }

    std::shared_ptr<RecordData> record_value(const Value& value) {
        auto record = std::get_if<std::shared_ptr<RecordData>>(&value.data);
        if (!record || !*record) throw std::runtime_error("record value expected");
        return *record;
    }

    std::shared_ptr<TableData> table_value(const Value& value) {
        auto table = std::get_if<std::shared_ptr<TableData>>(&value.data);
        if (!table || !*table) throw std::runtime_error("table value expected");
        return *table;
    }

    void show_table(const std::shared_ptr<TableData>& table, const std::vector<std::string>* columns = nullptr) {
        const auto& names = columns ? *columns : table->columns;
        for (size_t i = 0; i < names.size(); ++i) {
            if (i) out << " | ";
            out << names[i];
        }
        out << '\n';
        for (const auto& item : table->rows) {
            for (size_t i = 0; i < names.size(); ++i) {
                if (i) out << " | ";
                auto field = item->fields.find(names[i]);
                out << (field == item->fields.end() ? "" : display(field->second));
            }
            out << '\n';
        }
    }

    bool query_matches(Node* query, const std::shared_ptr<RecordData>& item) {
        if (query->kind != "select_where") return true;
        auto previous = row;
        row = item;
        bool matches = truth(eval(query->children[1]));
        row = previous;
        return matches;
    }

    std::shared_ptr<TableData> select(Node* query, bool print_result) {
        auto source = table_value(lookup(query->value));
        auto result = std::make_shared<TableData>();
        result->record_type = source->record_type;
        for (Node* field : query->children[0]->children) result->columns.push_back(field->value);
        for (const auto& item : source->rows) if (query_matches(query, item)) {
            auto copied = std::get<std::shared_ptr<RecordData>>(clone(Value(item)).data);
            result->rows.push_back(copied);
        }
        if (print_result) show_table(result);
        return result;
    }

    void invoke(Node* call) {
        auto found = functions.find(call->value);
        if (found == functions.end()) throw std::runtime_error("undefined function '" + call->value + "'");
        if (++call_depth > 256) {
            --call_depth;
            throw std::runtime_error("maximum function call depth exceeded");
        }
        Node* function = found->second;
        Node* params = function->children[0];
        Node* body = function->children[1];
        scopes.emplace_back();
        for (size_t i = 0; i < params->children.size(); ++i) {
            scopes.back()[params->children[i]->value] = clone(eval(call->children[0]->children[i]));
        }
        initialize_locals(body->children[0]);
        execute_statements(body->children[1]);
        scopes.pop_back();
        --call_depth;
    }

    void execute_statement(Node* stmt) {
        if (stmt->kind == "assign") {
            Value value = clone(eval(stmt->children[0]));
            Value* target = find(stmt->value);
            if (!target) throw std::runtime_error("unknown assignment target '" + stmt->value + "'");
            *target = std::move(value);
        } else if (stmt->kind == "field_assign") {
            auto record = record_value(lookup(stmt->value));
            record->fields[stmt->children[0]->value] = clone(eval(stmt->children[1]));
        } else if (stmt->kind == "call") {
            invoke(stmt);
        } else if (stmt->kind == "print") {
            out << display(eval(stmt->children[0])) << '\n';
        } else if (stmt->kind == "show") {
            show_table(table_value(lookup(stmt->value)));
        } else if (stmt->kind == "if" || stmt->kind == "if_else") {
            bool condition = truth(eval(stmt->children[0]));
            Node* chosen = condition ? stmt->children[1] : (stmt->kind == "if_else" ? stmt->children[2] : nullptr);
            if (chosen) {
                scopes.emplace_back();
                execute_statements(chosen->children[1]);
                scopes.pop_back();
            }
        } else if (stmt->kind == "foreach") {
            auto table = table_value(lookup(stmt->children[0]->value));
            scopes.emplace_back();
            for (const auto& item : table->rows) {
                scopes.back()[stmt->value] = Value(item);
                execute_statements(stmt->children[1]->children[1]);
            }
            scopes.pop_back();
        } else if (stmt->kind == "insert") {
            auto table = table_value(lookup(stmt->value));
            auto item = record_value(eval(stmt->children[0]));
            table->rows.push_back(std::get<std::shared_ptr<RecordData>>(clone(Value(item)).data));
        } else if (stmt->kind == "update" || stmt->kind == "update_where") {
            auto table = table_value(lookup(stmt->value));
            for (const auto& item : table->rows) {
                auto previous = row;
                row = item;
                bool matches = stmt->kind != "update_where" || truth(eval(stmt->children[1]));
                if (matches) {
                    std::vector<std::pair<std::string, Value>> updates;
                    for (Node* update : stmt->children[0]->children) updates.emplace_back(update->value, clone(eval(update->children[0])));
                    for (auto& update : updates) item->fields[update.first] = std::move(update.second);
                }
                row = previous;
            }
        } else if (stmt->kind == "delete" || stmt->kind == "delete_where") {
            auto table = table_value(lookup(stmt->value));
            if (stmt->kind == "delete") table->rows.clear();
            else {
                auto& rows = table->rows;
                rows.erase(std::remove_if(rows.begin(), rows.end(), [&](const auto& item) {
                    auto previous = row;
                    row = item;
                    bool remove = truth(eval(stmt->children[0]));
                    row = previous;
                    return remove;
                }), rows.end());
            }
        } else if (stmt->kind == "select" || stmt->kind == "select_where") {
            select(stmt, true);
        } else if (stmt->kind == "select_assign") {
            Value* target = find(stmt->value);
            if (!target) throw std::runtime_error("unknown select assignment target '" + stmt->value + "'");
            *target = Value(select(stmt->children[0], false));
        }
    }

    void execute_statements(Node* statements) {
        for (Node* statement : statements->children) execute_statement(statement);
    }

public:
    Runtime(Node* root, std::ostream& output) : program(root), out(output) {}

    void run() {
        Node* items = program->children[0];
        for (Node* item : items->children) {
            if (item->kind == "record") {
                auto& fields = schemas[item->value];
                for (Node* field : item->children[0]->children) fields.push_back({field->value, field->children[0]});
            } else if (item->kind == "function") functions[item->value] = item;
        }
        Node* declarations = make_node("declarations");
        for (Node* item : items->children) if (item->kind == "declaration") declarations->children.push_back(item);
        initialize_declarations(declarations, globals);
        Node* body = program->children[1]->children[0];
        scopes.emplace_back();
        initialize_locals(body->children[0]);
        execute_statements(body->children[1]);
        scopes.pop_back();
    }
};
}

bool execute_program(Node* program, std::ostream& output, std::ostream& errors) {
    try {
        Runtime(program, output).run();
        return true;
    } catch (const std::exception& exception) {
        errors << "runtime error: " << exception.what() << '\n';
        return false;
    }
}
