/* Definitions */
%{
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "alpha.h"
#include "parser.h"

struct nested_comment_t *nested_comment_head = NULL;

double token_count = 0;
int comment_nesting_level = 0;
int string_start_line = 0;
char *strbuf = NULL;

struct alpha_token_t* add_token(const char *content, const char *category, const char *subcategory, const char *type) {
    struct alpha_token_t *new_token = (struct alpha_token_t *)malloc(sizeof(struct alpha_token_t));
    new_token->numline = yylineno;
    new_token->numToken = ++token_count;
    new_token->content = strdup(content);
    new_token->category = strdup(category);
    new_token->subcategory = strdup(subcategory);
    new_token->type = strdup(type);
    new_token->next = NULL;

    return new_token;
}

void append_to_strbuf(const char *text) {
    if (strbuf == NULL) {
        strbuf = strdup(text);
    } else {
        size_t new_size = strlen(strbuf) + strlen(text) + 1;
        strbuf = (char *)realloc(strbuf, new_size);
        strcat(strbuf, text);
    }
}

%}

%x COMMENT
%x SC_STRING
%option yylineno
%option noyywrap
%option nounput noinput

IF              "if"
ELSE            "else"
WHILE           "while"
FOR             "for"
FUNCTION        "function"
RETURN          "return"
BREAK           "break"
CONTINUE        "continue"
AND             "and"
NOT             "not"
OR              "or"
LOCAL           "local"
TRUE            "true"
FALSE           "false"
NIL             "nil"

ASSIGN          "="
ADD             "+"
SUBTRACT        "-"
MULTIPLY        "*"
DIVIDE          "/"
PERCENT         "%"
EQUALS          "=="
NOTEQUALS       "!="
PLUSPLUS        "++"
MINUSMINUS      "--"
GREATER         ">"
LESS            "<"
GREATEREQUAL    ">="
LESSEQUAL       "<="

INT             [0-9]+

REAL            [0-9]+\.[0-9]+

STRING_OP          \"

LEFTBRACKET     \{
RIGHTBRACKET    \}
LEFTSQUARE      \[
RIGHTSQUARE     \]
LEFTPAREN       \(
RIGHTPAREN      \)
SEMICOLON       \;
COMMA           \,
COLON           \:
DOUBLECOLONS    \:\:
DOT             \.
DOUBLEDOTS      \.\.

ID              [a-zA-Z][a-zA-Z0-9_]*

LINECOMMENT     "//".*
BLOCKCOMMENT    "/*"
ENDBLOCKCOMMENT "*/"

WHITESPACE          [ \t\r\f\v]+
NEWLINE         \n

OTHER           .


/* Rules */
%%
{NEWLINE}           { /* ignore newline */ }
{WHITESPACE}            { /* Ignore whitespace */ }
{IF}                { yylval.token = add_token(yytext, "KEYWORD", "IF", "enumerated"); return IF; }
{ELSE}              { yylval.token = add_token(yytext, "KEYWORD", "ELSE", "enumerated"); return ELSE; }
{WHILE}             { yylval.token = add_token(yytext, "KEYWORD", "WHILE", "enumerated"); return WHILE; }
{FOR}               { yylval.token = add_token(yytext, "KEYWORD", "FOR", "enumerated"); return FOR; }
{FUNCTION}          { yylval.token = add_token(yytext, "KEYWORD", "FUNCTION", "enumerated"); return FUNCTION; }
{RETURN}            { yylval.token = add_token(yytext, "KEYWORD", "RETURN", "enumerated"); return RETURN; }
{BREAK}             { yylval.token = add_token(yytext, "KEYWORD", "BREAK", "enumerated"); return BREAK; }
{CONTINUE}          { yylval.token = add_token(yytext, "KEYWORD", "CONTINUE", "enumerated"); return CONTINUE; }
{AND}               { yylval.token = add_token(yytext, "KEYWORD", "AND", "enumerated"); return AND; }
{NOT}               { yylval.token = add_token(yytext, "KEYWORD", "NOT", "enumerated"); return NOT; }
{OR}                { yylval.token = add_token(yytext, "KEYWORD", "OR", "enumerated"); return OR; }
{LOCAL}             { yylval.token = add_token(yytext, "KEYWORD", "LOCAL", "enumerated"); return LOCAL; }
{TRUE}              { yylval.token = add_token(yytext, "KEYWORD", "TRUE", "enumerated"); return TRUE; }
{FALSE}             { yylval.token = add_token(yytext, "KEYWORD", "FALSE", "enumerated"); return FALSE; }
{NIL}               { yylval.token = add_token(yytext, "KEYWORD", "NIL", "enumerated"); return NIL; }

{ASSIGN}            { yylval.token = add_token(yytext, "OPERATOR", "ASSIGNMENT", "enumerated"); return ASSIGN; }
{ADD}               { yylval.token = add_token(yytext, "OPERATOR", "PLUS", "enumerated"); return ADD; }
{SUBTRACT}          { yylval.token = add_token(yytext, "OPERATOR", "MINUS", "enumerated"); return SUBTRACT; }
{MULTIPLY}          { yylval.token = add_token(yytext, "OPERATOR", "MULTIPLY", "enumerated"); return MULTIPLY; }
{DIVIDE}            { yylval.token = add_token(yytext, "OPERATOR", "DIVIDE", "enumerated"); return DIVIDE; }
{PERCENT}           { yylval.token = add_token(yytext, "OPERATOR", "MODULO", "enumerated"); return PERCENT; }
{EQUALS}            { yylval.token = add_token(yytext, "OPERATOR", "EQUAL", "enumerated"); return EQUALS; }
{NOTEQUALS}         { yylval.token = add_token(yytext, "OPERATOR", "NOT_EQUAL", "enumerated"); return NOTEQUALS; }
{PLUSPLUS}          { yylval.token = add_token(yytext, "OPERATOR", "PLUS_PLUS", "enumerated"); return PLUSPLUS; }
{MINUSMINUS}        { yylval.token = add_token(yytext, "OPERATOR", "MINUS_MINUS", "enumerated"); return MINUSMINUS; }
{GREATER}           { yylval.token = add_token(yytext, "OPERATOR", "GREATER", "enumerated"); return GREATER; }
{LESS}              { yylval.token = add_token(yytext, "OPERATOR", "LESS", "enumerated"); return LESS; }
{GREATEREQUAL}      { yylval.token = add_token(yytext, "OPERATOR", "GREATEREQUAL", "enumerated"); return GREATEREQUAL; }
{LESSEQUAL}         { yylval.token = add_token(yytext, "OPERATOR", "LESSEQUAL", "enumerated"); return LESSEQUAL; }

{INT}               { yylval.token = add_token(yytext, "INTCONST", yytext, "integer"); return INT; }

{REAL}              { yylval.token = add_token(yytext, "REALCONST", yytext, "real"); return REAL; }

{LEFTBRACKET}       { yylval.token = add_token(yytext, "PUNCTUATION", "LEFT_BRACE", "enumerated"); return LEFTBRACE; }
{RIGHTBRACKET}      { yylval.token = add_token(yytext, "PUNCTUATION", "RIGHT_BRACE", "enumerated"); return RIGHTBRACE; }
{LEFTSQUARE}        { yylval.token = add_token(yytext, "PUNCTUATION", "LEFT_SQUARE", "enumerated"); return LEFTSQUARE; }
{RIGHTSQUARE}       { yylval.token = add_token(yytext, "PUNCTUATION", "RIGHT_SQUARE", "enumerated"); return RIGHTSQUARE; }
{LEFTPAREN}         { yylval.token = add_token(yytext, "PUNCTUATION", "LEFT_PAREN", "enumerated"); return LEFTPAREN; }
{RIGHTPAREN}        { yylval.token = add_token(yytext, "PUNCTUATION", "RIGHT_PAREN", "enumerated"); return RIGHTPAREN; }
{SEMICOLON}         { yylval.token = add_token(yytext, "PUNCTUATION", "SEMICOLON", "enumerated"); return SEMICOLON; }
{COMMA}             { yylval.token = add_token(yytext, "PUNCTUATION", "COMMA", "enumerated"); return COMMA; }
{COLON}             { yylval.token = add_token(yytext, "PUNCTUATION", "COLON", "enumerated"); return COLON; }
{DOUBLECOLONS}      { yylval.token = add_token(yytext, "PUNCTUATION", "DOUBLECOLONS", "enumerated"); return DOUBLECOLONS; }
{DOT}               { yylval.token = add_token(yytext, "PUNCTUATION", "DOT", "enumerated"); return DOT; }
{DOUBLEDOTS}        { yylval.token = add_token(yytext, "PUNCTUATION", "DOUBLEDOTS", "enumerated"); return DOUBLEDOTS; }

{ID}                { yylval.token = add_token(yytext, "IDENT", yytext, "char*"); return ID; }

    /* Comments */

{LINECOMMENT}       { /* silently consume line comments */ }

{BLOCKCOMMENT}      {
    comment_nesting_level++;
    struct nested_comment_t *new_comment = malloc(sizeof(struct nested_comment_t));
    new_comment->start_line = yylineno;
    new_comment->next = nested_comment_head;
    nested_comment_head = new_comment;
    BEGIN(COMMENT);
}

<COMMENT>{BLOCKCOMMENT} {
    comment_nesting_level++;
    struct nested_comment_t *new_comment = malloc(sizeof(struct nested_comment_t));
    new_comment->start_line = yylineno;
    new_comment->next = nested_comment_head;
    nested_comment_head = new_comment;
}
<COMMENT>{ENDBLOCKCOMMENT} {
    comment_nesting_level--;
    struct nested_comment_t *temp = nested_comment_head;
    nested_comment_head = nested_comment_head->next;
    free(temp);
    if (comment_nesting_level == 0) {
        BEGIN(INITIAL);
    }
}
<COMMENT>\n {}
<COMMENT>.  {}
<COMMENT><<EOF>> {
    printf("Error: Unclosed Comment Starting At Line %d\n", nested_comment_head ? nested_comment_head->start_line : 0);
    exit(1);
}

    /* String handling */

{STRING_OP}        { free(strbuf); strbuf = NULL; string_start_line = yylineno; BEGIN(SC_STRING); }
<SC_STRING>{STRING_OP} {
    yylval.token = add_token(strbuf ? strbuf : "", "STRING", strbuf ? strbuf : "", "char*");
    yylval.token->numline = string_start_line;
    free(strbuf);
    strbuf = NULL;
    BEGIN(INITIAL);
    return STRING;
}

<SC_STRING>.  { append_to_strbuf(yytext); }
<SC_STRING>\n { append_to_strbuf("\n"); }

<SC_STRING>\\\" { append_to_strbuf("\""); }
<SC_STRING>\\\\ { append_to_strbuf("\\"); }

<SC_STRING>\\n  { append_to_strbuf("\n"); }
<SC_STRING>\\t  { append_to_strbuf("\t"); }

<SC_STRING><<EOF>> {
    fprintf(stderr, "Unclosed String At Line %d\n", string_start_line);
    exit(1);
}
<SC_STRING>\\. { fprintf(stderr, "Warning: Unknown Escape \"%s\" At Line %d\n", yytext, yylineno); append_to_strbuf(yytext); }

    /* Catch-all for unrecognized characters */

{OTHER} {
    fprintf(stderr, "Undefined Input At Line %d\n", yylineno);
    exit(1);
}
%%