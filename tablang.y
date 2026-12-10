%{
#include <cstdio>
#include <cstdlib>
#include <cstring>

extern int yylex();
extern int yylineno;
extern FILE* yyin;
void yyerror(const char* s);
%}

%union {
    int ival;
    float fval;
    bool bval;
    char* str;
}

%token <str> INT FLOAT STRING BOOL ID STRING_VAL
%token <ival> INT_VAL
%token <fval> FLOAT_VAL
%token <bval> BOOL_VAL
%token RECORD TABLE RUN IF ELSE FOREACH IN
%token INSERT INTO UPDATE SET DELETE FROM SELECT WHERE
%token PRINT SHOW
%token ASSIGN EQ NEQ LE GE AND OR

%start program

%%

program
    : global_declarations run_block
    ;

global_declarations
    :
    | global_declarations global_decl
    ;

global_decl
    : record_decl
    | var_decl
    | func_decl
    ;

record_decl
    : RECORD ID '{' field_decl_list '}' ';'
    ;

field_decl_list
    : field_decl
    | field_decl_list field_decl
    ;

field_decl
    : base_type ID ';'
    ;

base_type
    : INT
    | FLOAT
    | STRING
    | BOOL
    ;

type_spec
    : base_type
    | ID
    | TABLE '<' ID '>'
    ;

var_decl
    : type_spec ID ';'
    ;

func_decl
    : type_spec ID '(' param_list_opt ')' '{' local_decls stmt_list '}'
    ;

param_list_opt
    :
    | param_list
    ;

param_list
    : param
    | param_list ',' param
    ;

param
    : type_spec ID
    ;

run_block
    : RUN '{' local_decls stmt_list '}'
    ;

local_decls
    :
    | local_decls var_decl
    ;

stmt_list
    :
    | stmt_list stmt
    ;

stmt
    : ';'
    ;

%%

void yyerror(const char* s) {
    fprintf(stderr, "Syntax error at line %d: %s\n", yylineno, s);
}

int main(int argc, char** argv) {
    if (argc > 1) {
        yyin = fopen(argv[1], "r");
        if (!yyin) {
            perror("Cannot open input file");
            return 1;
        }
    }
    if (yyparse() == 0) {
        printf("Program syntax is valid!\n");
    }
    return 0;
}
