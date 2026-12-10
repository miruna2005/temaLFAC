#pragma once
#include <string>
#include <utility>
#include <unordered_set>
#include <vector>

struct Node {
    std::string kind;
    std::string value;
    std::vector<Node*> children;
    Node(std::string k, std::string v = {}, std::vector<Node*> c = {}) : kind(std::move(k)), value(std::move(v)), children(std::move(c)) {}
};

inline Node* make_node(const char* kind, const char* value = "", std::vector<Node*> children = {}) {
    return new Node(kind, value, std::move(children));
}

struct ParseContext {
    Node* program = nullptr;
    std::unordered_set<std::string> record_types;
};
