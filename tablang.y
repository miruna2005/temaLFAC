%{
#include <iostream>
#include "AST.h"
int yylex();
extern int yylineno;
void yyerror(const char* message);
void register_record_name(const char* name);
%}
%code requires { 
   #include <vector> 
   class ASTNode;
    }
%define parse.error detailed
%union { char* text; ASTNode* node; std::vector<ASTNode*>* nodeList;}
%token <text> IDENT RECORD_NAME
%token <text> INT_LITERAL FLOAT_LITERAL STRING_LITERAL
%type <text> identifier record_identifier
%type <node> expression primary record_literal field_value update_assignment statement   
%type <nodeList> field_values update_assignments field_list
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
identifier: IDENT { $$=$1; }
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
statement: identifier assignment_operator expression ';' {
    ASTNode* idNode=new ASTNode(ExprType::None, NodeKind::Id, $1);
    $$=new ASTNode($3->type, NodeKind::Assign, ":=",{idNode, $3});
}
 | identifier '.' identifier assignment_operator expression ';' {
    ASTNode* fldNode=new ASTNode(ExprType::None, NodeKind::Field, std::string($1) + "." + std::string($3));
    $$=new ASTNode($5->type, NodeKind::Assign, ":=", {fldNode, $5});
 }
 | identifier '(' arguments ')' ';' {$$=nullptr;}
 | PRINT '(' expression ')' ';' {$$=new ASTNode($3->type, NodeKind::Print, "Print", {$3});}
 | SHOW '(' identifier ')' ';' {
    ASTNode* idNode=new ASTNode(ExprType::Table, NodeKind::Id, $3);
    $$=new ASTNode(ExprType::None, NodeKind::Show, "Show", {idNode});

 }
 | IF '(' expression ')' block {$$=nullptr;}
 | IF '(' expression ')' block ELSE block {$$=nullptr;}
 | FOREACH '(' identifier IN identifier ')' block {$$=nullptr;}
 | INSERT identifier '=' expression ';' {
    ASTNode* tNode=new ASTNode(ExprType::Table, NodeKind::Id, $2);
    $$=new ASTNode(ExprType::None, NodeKind::Insert, "insert", {tNode,$4});
 }
 | UPDATE identifier SET update_assignments ';' {
   std::vector<ASTNode*> kids={new ASTNode(ExprType::Table,NodeKind::Id, $2)};
   kids.insert(kids.end(), $4->begin(), $4->end());
   delete $4;
   $$=new ASTNode(ExprType::None, NodeKind::Update, "update", kids);
 }
 | UPDATE identifier SET update_assignments WHERE expression ';' {
   std::vector<ASTNode*> kids={new ASTNode(ExprType::Table,NodeKind::Id, $2), $6};
   kids.insert(kids.end(), $4->begin(), $4->end());
   delete $4;
   $$=new ASTNode(ExprType::None, NodeKind::Update, "update", kids);
 }
 | DELETE identifier ';' {
    ASTNode* tNode=new ASTNode(ExprType::Table, NodeKind::Id, $2);
    $$=new ASTNode(ExprType::None, NodeKind::Delete, "delete", {tNode});
 }
 | DELETE identifier WHERE expression ';' {
    ASTNode* tNode=new ASTNode(ExprType::Table, NodeKind::Id, $2);
    $$=new ASTNode(ExprType::None, NodeKind::Delete, "delete", {tNode,$4});
 }
 | SELECT field_list FROM identifier ';' {
   std::vector<ASTNode*> kids={new ASTNode(ExprType::Table,NodeKind::Id, $4)};
   kids.insert(kids.end(), $2->begin(), $2->end());
   delete $2;
   $$=new ASTNode(ExprType::Table, NodeKind::Select, "select", kids);
 }
 | SELECT field_list FROM identifier WHERE expression ';' {
   std::vector<ASTNode*> kids={new ASTNode(ExprType::Table,NodeKind::Id, $4), $6};
   kids.insert(kids.end(), $2->begin(), $2->end());
   delete $2;
   $$=new ASTNode(ExprType::Table, NodeKind::Select, "select", kids);
 }
 | identifier assignment_operator SELECT field_list FROM identifier ';' {
   ASTNode* idNode=new ASTNode(ExprType::Table,NodeKind::Id, $1);
   std::vector<ASTNode*> kids={new ASTNode(ExprType::Table,NodeKind::Id, $6)};
   kids.insert(kids.end(), $4->begin(), $4->end());
   delete $4;
   ASTNode* selNode= new ASTNode(ExprType::Table, NodeKind::Select, "select",kids);
   $$=new ASTNode(ExprType::Table, NodeKind::Assign, ":=", {idNode, selNode});
 }
 | identifier assignment_operator SELECT field_list FROM identifier WHERE expression ';' {
   ASTNode* idNode=new ASTNode(ExprType::Table,NodeKind::Id, $1);
   std::vector<ASTNode*> kids={new ASTNode(ExprType::Table,NodeKind::Id, $6),$8};
   kids.insert(kids.end(), $4->begin(), $4->end());
   delete $4;
   ASTNode* selNode= new ASTNode(ExprType::Table, NodeKind::Select, "select",kids);
   $$=new ASTNode(ExprType::Table, NodeKind::Assign, ":=", {idNode, selNode});
 }
;
assignment_operator: '=' | ASSIGN
;
update_assignments: update_assignment {
   $$=new std::vector<ASTNode*>();
   $$->push_back($1);
}
 | update_assignments ',' update_assignment {
   $1->push_back($3);
   $$=$1;
 }
;
update_assignment: identifier '=' expression {$$=new ASTNode($3->type, NodeKind::Assign, $1, {$3});}
;
field_list: identifier {
   $$=new std::vector<ASTNode*>();
   $$->push_back(new ASTNode(ExprType::None, NodeKind::Id, $1));
}
 | field_list ',' identifier {
   $1->push_back(new ASTNode(ExprType::None, NodeKind::Id,$3));
   $$=$1;
 }
;
record_literal: record_identifier '{' field_values '}' {
   $$=new ASTNode(ExprType::Record, NodeKind::RecordLit, $1, *$3);
   delete $3;
   }
;
field_values: %empty { 
   $$=new std::vector<ASTNode*>();
}
 | field_value {
   $$=new std::vector<ASTNode*>();
   $$->push_back($1);
 }
 | field_values ',' field_value {
   $1->push_back($3);
   $$=$1;
 }
;
field_value: identifier ':' expression {$$=new ASTNode($3->type, NodeKind::Assign, $1, {$3});}
;
arguments: %empty
 | argument_list
;
argument_list: expression
 | argument_list ',' expression
;
expression: expression '+' expression { $$ = new ASTNode($1->type, NodeKind::Op, "+", {$1, $3}); }
 | expression '-' expression {$$=new ASTNode($1->type, NodeKind::Op, "-", {$1, $3});}
 | expression '*' expression {$$=new ASTNode($1->type, NodeKind::Op, "*", {$1, $3});}
 | expression '/' expression {$$=new ASTNode($1->type, NodeKind::Op, "/", {$1, $3});}
 | expression '%' expression {$$=new ASTNode(ExprType::Int, NodeKind::Op, "%", {$1, $3});}
 | expression EQ expression {$$=new ASTNode(ExprType::Bool, NodeKind::Op, "==", {$1, $3});}
 | expression NE expression {$$=new ASTNode(ExprType::Bool, NodeKind::Op, "!=", {$1, $3});}
 | expression '<' expression {$$=new ASTNode(ExprType::Bool, NodeKind::Op, "<", {$1, $3});}
 | expression '>' expression {$$=new ASTNode(ExprType::Bool, NodeKind::Op, ">", {$1, $3});}
 | expression LE expression {$$=new ASTNode(ExprType::Bool, NodeKind::Op, "<=", {$1, $3});}
 | expression GE expression {$$=new ASTNode(ExprType::Bool, NodeKind::Op, ">=", {$1, $3});}
 | expression AND expression{$$=new ASTNode(ExprType::Bool, NodeKind::Op, "&&", {$1, $3});}
 | expression OR expression {$$=new ASTNode(ExprType::Bool, NodeKind::Op, "||", {$1, $3});}
 | '!' expression {$$=new ASTNode(ExprType::Bool, NodeKind::Op, "!", {$2});}
 | '-' expression %prec UMINUS {$$=new ASTNode($2->type, NodeKind::Op, "-", {$2});}
 | primary { $$ = $1; }
;
primary: INT_LITERAL { $$ = new ASTNode(ExprType::Int, NodeKind::Const, $1); }
 | FLOAT_LITERAL { $$ = new ASTNode(ExprType::Float, NodeKind::Const, $1); }
 | STRING_LITERAL { $$ = new ASTNode(ExprType::String, NodeKind::Const, $1); }
 | TRUE { $$ = new ASTNode(ExprType::Bool, NodeKind::Const, "true"); }
 | FALSE { $$ = new ASTNode(ExprType::Bool, NodeKind::Const, "false"); }
 | identifier { $$ = new ASTNode(ExprType::None, NodeKind::Id, $1); }
 | identifier '.' identifier { $$ = new ASTNode(ExprType::None, NodeKind::Field, std::string($1) + "." + std::string($3)); }
 | identifier '(' arguments ')' { $$ = new ASTNode(ExprType::None, NodeKind::Other, "OTHER"); }
 | '(' expression ')' {$$=$2;}
 | record_literal {$$=$1;}
;
%%
