%{
#include <iostream>
int yylex();
extern int yylineno;
void yyerror(const char* message);
void register_record_name(const char* name);
%}
%define parse.error detailed
%union { char* text; }
%token <text> IDENT RECORD_NAME
%token INT_LITERAL FLOAT_LITERAL STRING_LITERAL
%type <text> record_identifier
%token INT FLOAT STRING BOOL TRUE FALSE RECORD TABLE FN RUN IF ELSE FOREACH IN
%token INSERT UPDATE DELETE SELECT FROM WHERE SET PRINT SHOW
%token OR AND EQ NE LE GE ASSIGN
%left OR
%left AND
%left EQ NE '<' '>' LE GE
%left '+' '-'
%left '*' '/' '%'
%precedence '!' UMINUS
%start program
%%
program: global_items run_block
;
global_items: %empty
 | global_items global_item
;
global_item: record_def | function_def | global_declaration
;
record_def: RECORD record_identifier '{' field_defs '}' { register_record_name($2); }
 | RECORD record_identifier '{' field_defs '}' ';' { register_record_name($2); }
;
field_defs: %empty
 | field_defs field_def
;
field_def: type identifier ';'
;
function_def: FN identifier '(' params ')' function_body
 | type identifier '(' params ')' function_body
;
params: %empty
 | param_list
;
param_list: param
 | param_list ',' param
;
param: type identifier
;
run_block: RUN function_body
;
function_body: '{' declarations statements '}'
;
block: '{' statements '}'
;
declarations: %empty
 | declarations declaration
;
global_declaration: type identifier ';'
 | type identifier assignment_operator expression ';'
;
declaration: type identifier ';'
 | type identifier assignment_operator expression ';'
;
identifier: IDENT
;
record_identifier: IDENT | RECORD_NAME
;
type: INT
 | FLOAT
 | STRING
 | BOOL
 | TABLE '<' record_identifier '>'
 | RECORD record_identifier
 | RECORD_NAME
;
statements: %empty
 | statements statement
;
statement: identifier assignment_operator expression ';'
 | identifier '.' identifier assignment_operator expression ';'
 | identifier '(' arguments ')' ';'
 | PRINT '(' expression ')' ';'
 | SHOW '(' identifier ')' ';'
 | IF '(' expression ')' block
 | IF '(' expression ')' block ELSE block
 | FOREACH '(' identifier IN identifier ')' block
 | INSERT identifier '=' expression ';'
 | UPDATE identifier SET update_assignments ';'
 | UPDATE identifier SET update_assignments WHERE expression ';'
 | DELETE identifier ';'
 | DELETE identifier WHERE expression ';'
 | SELECT field_list FROM identifier ';'
 | SELECT field_list FROM identifier WHERE expression ';'
 | identifier assignment_operator SELECT field_list FROM identifier ';'
 | identifier assignment_operator SELECT field_list FROM identifier WHERE expression ';'
;
assignment_operator: '=' | ASSIGN
;
update_assignments: update_assignment
 | update_assignments ',' update_assignment
;
update_assignment: identifier '=' expression
;
field_list: identifier
 | field_list ',' identifier
;
record_literal: record_identifier '{' field_values '}'
;
field_values: %empty
 | field_value
 | field_values ',' field_value
;
field_value: identifier ':' expression
;
arguments: %empty
 | argument_list
;
argument_list: expression
 | argument_list ',' expression
;
expression: expression '+' expression
 | expression '-' expression
 | expression '*' expression
 | expression '/' expression
 | expression '%' expression
 | expression EQ expression
 | expression NE expression
 | expression '<' expression
 | expression '>' expression
 | expression LE expression
 | expression GE expression
 | expression AND expression
 | expression OR expression
 | '!' expression
 | '-' expression %prec UMINUS
 | primary
;
primary: INT_LITERAL
 | FLOAT_LITERAL
 | STRING_LITERAL
 | TRUE
 | FALSE
 | identifier
 | identifier '.' identifier
 | identifier '(' arguments ')'
 | '(' expression ')'
 | record_literal
;
%%
