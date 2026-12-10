%option noyywrap yylineno
%{
#include "ast.hpp"
#include "tablang.tab.h"
#include <cstdlib>
#include <cstring>
extern int yylineno;
#define YY_DECL int yylex(ParseContext* context)
%}
%%
[ \t\r\n]+                  ;
"//"[^\n]*                  ;
"int"                       return INT;
"float"                     return FLOAT;
"string"                    return STRING;
"bool"                      return BOOL;
"record"                    return RECORD;
"table"                     return TABLE;
"fn"                        return FN;
"run"                       return RUN;
"if"                        return IF;
"else"                      return ELSE;
"foreach"                   return FOREACH;
"in"                        return IN;
"insert"                    return INSERT;
"update"                    return UPDATE;
"delete"                    return DELETE;
"select"                    return SELECT;
"from"                      return FROM;
"where"                     return WHERE;
"set"                       return SET;
"Print"                     return PRINT;
"Show"                      return SHOW;
"true"                      return TRUE;
"false"                     return FALSE;
"and"                       return AND;
"or"                        return OR;
"&&"                        return AND;
"||"                        return OR;
":="                        return ASSIGN;
"=="                        return EQ;
"!="                        return NE;
"<="                        return LE;
">="                        return GE;
[0-9]+\.[0-9]+([eE][+-]?[0-9]+)? { yylval.text = strdup(yytext); return FLOAT_LITERAL; }
[0-9]+                      { yylval.text = strdup(yytext); return INT_LITERAL; }
\"([^\\\"]|\\.)*\"        { yylval.text = strdup(yytext); return STRING_LITERAL; }
[A-Za-z_][A-Za-z0-9_]*     { yylval.text = strdup(yytext); return context->record_types.count(yytext) ? RECORD_NAME : IDENT; }
.                           return yytext[0];
%%
