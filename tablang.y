%{
#include "ast.hpp"
#include <cstdio>
#include <iostream>
int yylex(ParseContext*);
extern int yylineno;
void yyerror(ParseContext*, const char*);
%}
%code requires { #include "ast.hpp" }
%parse-param { ParseContext* context }
%lex-param { ParseContext* context }
%define parse.error detailed
%union { char* text; Node* node; }
%token <text> IDENT RECORD_NAME INT_LITERAL FLOAT_LITERAL STRING_LITERAL
%token INT FLOAT STRING BOOL TRUE FALSE RECORD TABLE FN RUN IF ELSE FOREACH IN
%token INSERT UPDATE DELETE SELECT FROM WHERE SET PRINT SHOW
%token OR AND EQ NE LE GE ASSIGN
%type <text> identifier record_identifier
%type <node> program global_items global_item record_def field_defs field_def function_def params param param_list run_block function_body block declarations declaration type
%type <node> statements statement expression primary arguments argument_list record_literal field_values field_value
%type <node> update_assignments update_assignment field_list
%left OR
%left AND
%left EQ NE '<' '>' LE GE
%left '+' '-'
%left '*' '/' '%'
%precedence '!' UMINUS
%start program
%%
program: global_items run_block { context->program = make_node("program", "", {$1, $2}); }
;
global_items: %empty { $$ = make_node("globals"); }
 | global_items global_item { $1->children.push_back($2); $$ = $1; }
;
global_item: record_def | function_def | declaration;
record_def: RECORD record_identifier '{' field_defs '}' { context->record_types.insert($2); $$ = make_node("record", $2, {$4}); }
 | RECORD record_identifier '{' field_defs '}' ';' { context->record_types.insert($2); $$ = make_node("record", $2, {$4}); }
;
field_defs: %empty { $$ = make_node("fields"); }
 | field_defs field_def { $1->children.push_back($2); $$ = $1; }
;
field_def: type identifier ';' { $$ = make_node("field", $2, {$1}); }
;
function_def: FN identifier '(' params ')' function_body { $$ = make_node("function", $2, {$4, $6, make_node("type", "void")}); }
 | type identifier '(' params ')' function_body { $$ = make_node("function", $2, {$4, $6, $1}); }
;
params: %empty { $$ = make_node("params"); }
 | param_list { $$ = $1; }
;
param_list: param { $$ = make_node("params", "", {$1}); }
 | param_list ',' param { $1->children.push_back($3); $$ = $1; }
;
param: type identifier { $$ = make_node("param", $2, {$1}); }
;
run_block: RUN function_body { $$ = make_node("run", "", {$2}); }
;
function_body: '{' declarations statements '}' { $$ = make_node("block", "", {$2, $3}); }
;
block: '{' statements '}' { $$ = make_node("block", "", {make_node("declarations"), $2}); }
;
declarations: %empty { $$ = make_node("declarations"); }
 | declarations declaration { $1->children.push_back($2); $$ = $1; }
;
declaration: type identifier ';' { $$ = make_node("declaration", $2, {$1}); }
 | type identifier assignment_operator expression ';' { $$ = make_node("declaration", $2, {$1, $4}); }
;
identifier: IDENT { $$ = $1; }
;
record_identifier: IDENT { $$ = $1; }
 | RECORD_NAME { $$ = $1; }
;
type: INT { $$ = make_node("type", "int"); }
 | FLOAT { $$ = make_node("type", "float"); }
 | STRING { $$ = make_node("type", "string"); }
 | BOOL { $$ = make_node("type", "bool"); }
 | TABLE '<' record_identifier '>' { $$ = make_node("table_type", $3); }
 | RECORD record_identifier { $$ = make_node("type", $2); }
 | RECORD_NAME { $$ = make_node("type", $1); }
;
statements: %empty { $$ = make_node("statements"); }
 | statements statement { $1->children.push_back($2); $$ = $1; }
;
statement: identifier assignment_operator expression ';' { $$ = make_node("assign", $1, {$3}); }
 | identifier '.' identifier assignment_operator expression ';' { $$ = make_node("field_assign", $1, {make_node("name", $3), $5}); }
 | identifier '(' arguments ')' ';' { $$ = make_node("call", $1, {$3}); }
 | PRINT '(' expression ')' ';' { $$ = make_node("print", "", {$3}); }
 | SHOW '(' identifier ')' ';' { $$ = make_node("show", $3); }
 | IF '(' expression ')' block { $$ = make_node("if", "", {$3, $5}); }
 | IF '(' expression ')' block ELSE block { $$ = make_node("if_else", "", {$3, $5, $7}); }
 | FOREACH '(' identifier IN identifier ')' block { $$ = make_node("foreach", $3, {make_node("name", $5), $7}); }
 | INSERT identifier '=' expression ';' { $$ = make_node("insert", $2, {$4}); }
 | UPDATE identifier SET update_assignments ';' { $$ = make_node("update", $2, {$4}); }
 | UPDATE identifier SET update_assignments WHERE expression ';' { $$ = make_node("update_where", $2, {$4, $6}); }
 | DELETE identifier ';' { $$ = make_node("delete", $2); }
 | DELETE identifier WHERE expression ';' { $$ = make_node("delete_where", $2, {$4}); }
 | SELECT field_list FROM identifier ';' { $$ = make_node("select", $4, {$2}); }
 | SELECT field_list FROM identifier WHERE expression ';' { $$ = make_node("select_where", $4, {$2, $6}); }
 | identifier assignment_operator SELECT field_list FROM identifier ';' { $$ = make_node("select_assign", $1, {make_node("select", $6, {$4})}); }
 | identifier assignment_operator SELECT field_list FROM identifier WHERE expression ';' { $$ = make_node("select_assign", $1, {make_node("select_where", $6, {$4, $8})}); }
;
assignment_operator: '=' | ASSIGN;
update_assignments: update_assignment { $$ = make_node("updates", "", {$1}); }
 | update_assignments ',' update_assignment { $1->children.push_back($3); $$ = $1; }
;
update_assignment: identifier '=' expression { $$ = make_node("update_field", $1, {$3}); }
;
field_list: identifier { $$ = make_node("field_list", "", {make_node("name", $1)}); }
 | field_list ',' identifier { $1->children.push_back(make_node("name", $3)); $$ = $1; }
;
record_literal: record_identifier '{' field_values '}' { $$ = make_node("record_literal", $1, {$3}); }
;
field_values: %empty { $$ = make_node("values"); }
 | field_value { $$ = make_node("values", "", {$1}); }
 | field_values ',' field_value { $1->children.push_back($3); $$ = $1; }
;
field_value: identifier ':' expression { $$ = make_node("field_value", $1, {$3}); }
;
arguments: %empty { $$ = make_node("arguments"); }
 | argument_list { $$ = $1; }
;
argument_list: expression { $$ = make_node("arguments", "", {$1}); }
 | argument_list ',' expression { $1->children.push_back($3); $$ = $1; }
;
expression: expression '+' expression { $$ = make_node("binary", "+", {$1, $3}); }
 | expression '-' expression { $$ = make_node("binary", "-", {$1, $3}); }
 | expression '*' expression { $$ = make_node("binary", "*", {$1, $3}); }
 | expression '/' expression { $$ = make_node("binary", "/", {$1, $3}); }
 | expression '%' expression { $$ = make_node("binary", "%", {$1, $3}); }
 | expression EQ expression { $$ = make_node("binary", "==", {$1, $3}); }
 | expression NE expression { $$ = make_node("binary", "!=", {$1, $3}); }
 | expression '<' expression { $$ = make_node("binary", "<", {$1, $3}); }
 | expression '>' expression { $$ = make_node("binary", ">", {$1, $3}); }
 | expression LE expression { $$ = make_node("binary", "<=", {$1, $3}); }
 | expression GE expression { $$ = make_node("binary", ">=", {$1, $3}); }
 | expression AND expression { $$ = make_node("binary", "and", {$1, $3}); }
 | expression OR expression { $$ = make_node("binary", "or", {$1, $3}); }
 | '!' expression { $$ = make_node("unary", "!", {$2}); }
 | '-' expression %prec UMINUS { $$ = make_node("unary", "-", {$2}); }
 | primary { $$ = $1; }
;
primary: INT_LITERAL { $$ = make_node("int", $1); }
 | FLOAT_LITERAL { $$ = make_node("float", $1); }
 | STRING_LITERAL { $$ = make_node("string", $1); }
 | TRUE { $$ = make_node("bool", "true"); }
 | FALSE { $$ = make_node("bool", "false"); }
 | identifier { $$ = make_node("name", $1); }
 | identifier '.' identifier { $$ = make_node("field", $1, {make_node("name", $3)}); }
 | '(' expression ')' { $$ = $2; }
 | record_literal { $$ = $1; }
;
%%
void yyerror(ParseContext*, const char* message) { std::cerr << "syntax error at line " << yylineno << ": " << message << '\n'; }
