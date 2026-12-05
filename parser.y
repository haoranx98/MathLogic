%{
#include "tseitin.h"

extern int yylex(void);
extern int yylineno;

void yyerror(const char* msg) {
    tseitin_report_error(msg, yylineno);
}
%}

%union {
    int lit;
}

%token <lit> VAR
%token NOT AND OR IMPLIES EQUIV LPAREN RPAREN EOL

%type <lit> expr

%left EQUIV
%right IMPLIES
%left OR
%left AND
%right NOT

%%

input
    : lines
    | lines expr
      { tseitin_finish_formula($2); }
    ;

lines
    : /* empty */
    | lines EOL
    | lines expr EOL
      { tseitin_finish_formula($2); }
    ;

expr
    : VAR
      { $$ = $1; }
    | LPAREN expr RPAREN
      { $$ = $2; }
    | NOT expr
      { $$ = tseitin_make_not($2); }
    | expr AND expr
      { $$ = tseitin_make_and($1, $3); }
    | expr OR expr
      { $$ = tseitin_make_or($1, $3); }
    | expr IMPLIES expr
      { $$ = tseitin_make_implies($1, $3); }
    | expr EQUIV expr
      { $$ = tseitin_make_equiv($1, $3); }
    ;

%%
