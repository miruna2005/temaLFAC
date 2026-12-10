#include "ast.hpp"
#include "semantic.hpp"
#include "runtime.hpp"
#include <iostream>
#include <string>

int yyparse(ParseContext*);
extern FILE* yyin;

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
    ParseContext context;
    int result = yyparse(&context);
    if (argc == 2) std::fclose(yyin);
    if (result != 0 || !context.program) return 1;
    std::cout << "Program parsed successfully.\n";
    if (!analyze_program(context.program, std::cout)) return 1;
    return execute_program(context.program, std::cout, std::cerr) ? 0 : 1;
}
