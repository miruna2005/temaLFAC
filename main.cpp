#include <cstdio>
#include <iostream>
#include <string>
#include <unordered_set>

int yyparse();
extern FILE* yyin;
extern int yylineno;

namespace {
std::unordered_set<std::string>& record_names() {
    static std::unordered_set<std::string> names;
    return names;
}
}

void register_record_name(const char* name) {
    record_names().insert(name);
}

bool is_record_name(const char* name) {
    return record_names().count(name) != 0;
}

void yyerror(const char* message) {
    std::cerr << "syntax error at line " << yylineno << ": " << message << '\n';
}

int main(int argc, char** argv) {
    if (argc > 2) {
        std::cerr << "usage: tablang [source-file]\n";
        return 2;
    }
    if (argc == 2) {
        yyin = std::fopen(argv[1], "r");
        if (!yyin) {
            std::cerr << "cannot open source file: " << argv[1] << '\n';
            return 2;
        }
    }
    int result = yyparse();
    if (argc == 2) std::fclose(yyin);
    if (result != 0) return 1;
    std::cout << "Program syntax is valid.\n";
    return 0;
}
