%{
#include <cstring>
#include "tablang.tab.h"
%}

%option noyywrap
%option nounput
%option yylineno

%%

"int"       { yylval.str = strdup(yytext); return INT; }
"float"     { yylval.str = strdup(yytext); return FLOAT; }
"string"    { yylval.str = strdup(yytext); return STRING; }
"bool"      { yylval.str = strdup(yytext); return BOOL; }
"record"    { return RECORD; }
"table"     { return TABLE; }
"run"       { return RUN; }
"if"        { return IF; }
"else"      { return ELSE; }
"foreach"   { return FOREACH; }
"in"        { return IN; }
"insert"    { return INSERT; }
"into"      { return INTO; }
"update"    { return UPDATE; }
"set"       { return SET; }
"delete"    { return DELETE; }
"from"      { return FROM; }
"select"    { return SELECT; }
"where"     { return WHERE; }
"Print"     { return PRINT; }
"Show"      { return SHOW; }

"true"      { yylval.bval = true; return BOOL_VAL; }
"false"     { yylval.bval = false; return BOOL_VAL; }

":="        { return ASSIGN; }
"=="        { return EQ; }
"!="        { return NEQ; }
"<="        { return LE; }
">="        { return GE; }
"&&"        { return AND; }
"||"        { return OR; }

[0-9]+\.[0-9]+  { yylval.fval = atof(yytext); return FLOAT_VAL; }
[0-9]+          { yylval.ival = atoi(yytext); return INT_VAL; }
\"[^\"\n]*\"    { yylval.str = strdup(yytext); return STRING_VAL; }
[a-zA-Z_][a-zA-Z0-9_]* { yylval.str = strdup(yytext); return ID; }

[ \t\r\n]+  { }
.           { return yytext[0]; }

%%
