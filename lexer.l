%{
#include "tseitin.h"
#include "parser.hpp"

extern int yyparse(void);
%}

%option noyywrap
%option nounput
%option noinput
%option yylineno

%%

[a-z][a-z0-9_]* {
    yylval.lit = tseitin_make_var(yytext);
    return VAR;
}

"!"             { return NOT; }
"&"             { return AND; }
"|"             { return OR; }
"$"             { return IMPLIES; }
"="             { return EQUIV; }
"("             { return LPAREN; }
")"             { return RPAREN; }

\r?\n           { return EOL; }
[ \t]+          { /* ignore whitespace */ }

.               { return static_cast<unsigned char>(yytext[0]); }

%%

int tseitin_lex_parse_string(const char* str) {
    yylineno = 1;
    YY_BUFFER_STATE buf = yy_scan_string(str);
    int rc = yyparse();
    yy_delete_buffer(buf);
    return rc;
}

int tseitin_lex_parse_file(FILE* fp) {
    yylineno = 1;
    yyrestart(fp);
    return yyparse();
}
