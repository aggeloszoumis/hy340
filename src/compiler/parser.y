%{
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "alpha.h"
#include "symtable.h"
#include "quad.h"
int is_builtin_id(const char *id);
extern int yylineno;
extern SymbolTableEntry *alpha_symTable;
void yyerror(const char *s);

unsigned int scope = 0;
// tracks whether we are in a function or not.
int function_depth = 0;
int anonymous_func_count = 0;
unsigned int scope_stack[100] = {0};
int stack_top = 0;
int loop_depth = 0; // used for break/continue backpatching
int loop_start_stack[100] = {0}; // to check functions inside loops

%}

%union {
    struct alpha_token_t *token;
    struct SymbolTableEntry *sym_entry;
    struct expr* exprValue;
    struct call_t * callType;
    struct stmt_t *stmtType;
}



%defines

%token <token> IF
%token <token> ELSE
%token <token> WHILE
%token <token> FOR
%token <token> FUNCTION
%token <token> RETURN
%token <token> BREAK
%token <token> CONTINUE
%token <token> AND
%token <token> NOT
%token <token> OR
%token <token> LOCAL
%token <token> TRUE
%token <token> FALSE
%token <token> NIL

%token <token> ASSIGN
%token <token> ADD
%token <token> SUBTRACT
%token <token> MULTIPLY
%token <token> DIVIDE
%token <token> PERCENT
%token <token> EQUALS
%token <token> NOTEQUALS
%token <token> PLUSPLUS
%token <token> MINUSMINUS
%token <token> GREATER
%token <token> LESS
%token <token> GREATEREQUAL
%token <token> LESSEQUAL

%token <token> INT
%token <token> REAL

%token <token> LEFTBRACE
%token <token> RIGHTBRACE
%token <token> LEFTSQUARE
%token <token> RIGHTSQUARE
%token <token> LEFTPAREN
%token <token> RIGHTPAREN
%token <token> SEMICOLON
%token <token> COMMA
%token <token> COLON
%token <token> DOUBLECOLONS
%token <token> DOT
%token <token> DOUBLEDOTS

%token <token> ID
%token <token> STRING

%right ASSIGN
%left OR
%left AND
%nonassoc EQUALS NOTEQUALS
%nonassoc GREATER GREATEREQUAL LESS LESSEQUAL
%left ADD SUBTRACT
%left MULTIPLY DIVIDE PERCENT
%right NOT PLUSPLUS MINUSMINUS UMINUS
%left DOT DOUBLEDOTS
%left LEFTSQUARE RIGHTSQUARE
%left LEFTPAREN RIGHTPAREN
%left LEFTBRACE RIGHTBRACE
%nonassoc IF
%nonassoc ELSE

%start program

%expect 0

%type <exprValue> const
%type <exprValue> lvalue
%type <exprValue> expr
%type <exprValue> term
%type <exprValue> primary
%type <exprValue> elist
%type <exprValue> elist2
%type <exprValue> assignexpr
%type <exprValue> indexed
%type <exprValue> indexed2
%type <exprValue> indexedelem
%type <exprValue> objectdef
%type <callType> callsuffix
%type <callType> normcall
%type <callType> methodcall
%type <exprValue> call
%type <exprValue> member
%type <exprValue> funcdef
%type <exprValue> ifprefix
%type <exprValue> M
%type <stmtType> stmt
%type <stmtType> stmt2
%type <stmtType> block
%type <stmtType> ifstmt
%type <stmtType> whilestmt
%type <stmtType> forstmt
%type <stmtType> returnstmt

%%

program
    :                                                                       { 
                                                                                expand();
                                                                                emit(jump, NULL, NULL, NULL, 1, yylineno); // entry point jump
                                                                            } 
    stmt2                                                                   {
                                                                                printf("program -> stmt2\n");
                                                                                printQuads();
                                                                            }
    ;

stmt
    : expr SEMICOLON                                                        {
                                                                                printf("stmt -> expr;\n");
                                                                                as_value($1, yylineno);
                                                                                $$ = newstmt();
                                                                            }
    | ifstmt                                                                { printf("stmt -> ifstmt\n"); $$ = $1; }
    | whilestmt                                                             { printf("stmt -> whilestmt\n"); $$ = newstmt(); }
    | forstmt                                                               { printf("stmt -> forstmt\n"); $$ = newstmt(); }
    | returnstmt                                                            { printf("stmt -> returnstmt\n"); $$ = newstmt(); }
    | BREAK SEMICOLON                                                       {
                                                                                printf("stmt -> break;\n");
                                                                                $$ = newstmt();
                                                                                if (loop_depth == 0) {
                                                                                    fprintf(stderr, "Error: 'break' statement not within a loop.\n");
                                                                                } else {
                                                                                    unsigned int break_quad = nextQuadLabel();
                                                                                    emit(jump, NULL, NULL, NULL, 0, yylineno);
                                                                                    $$->breakList = newBackpatchList(break_quad);
                                                                                }
                                                                            }
    | CONTINUE SEMICOLON                                                    {
                                                                                printf("stmt -> continue;\n");
                                                                                $$ = newstmt();
                                                                                if (loop_depth == 0) {
                                                                                    fprintf(stderr, "Error: 'continue' statement not within a loop.\n");
                                                                                } else {
                                                                                    unsigned int continue_quad = nextQuadLabel();
                                                                                    emit(jump, NULL, NULL, NULL, 0, yylineno);
                                                                                    $$->contList = newBackpatchList(continue_quad);
                                                                                }
                                                                            }
    | block                                                                 { printf("stmt -> block\n"); $$ = $1; }
    | funcdef                                                               { printf("stmt -> funcdef\n"); $$ = newstmt(); }
    | SEMICOLON                                                             { printf("stmt -> ;\n"); $$ = newstmt(); }
    ;

stmt2
    : stmt stmt2                                                            {
                                                                                printf("stmt2 -> stmt stmt2\n");
                                                                                $$ = newstmt();
                                                                                $$->breakList = mergeBackpatchLists($1->breakList, $2->breakList);
                                                                                $$->contList = mergeBackpatchLists($1->contList, $2->contList);
                                                                            }
    |                                                                       { printf("stmt2 -> empty\n"); $$ = newstmt(); }
    ;

expr
    : assignexpr                                                            { printf("expr -> assignexpr\n"); $$ = $1; }
    | expr ADD expr                                                         {
                                                                                printf("expr -> expr + expr\n");
                                                                                $1 = as_value($1, yylineno);
                                                                                $3 = as_value($3, yylineno);

                                                                                $$ = newexpr(arithexpr_e);
                                                                                $$->sym = newTemp();

                                                                                emit(add, $1, $3, $$, 0, yylineno);
                                                                            }
    | expr SUBTRACT expr                                                    {
                                                                                printf("expr -> expr - expr\n");
                                                                                $1 = as_value($1, yylineno);
                                                                                $3 = as_value($3, yylineno);

                                                                                $$ = newexpr(arithexpr_e);
                                                                                $$->sym = newTemp();

                                                                                emit(sub, $1, $3, $$, 0, yylineno);
                                                                            }
    | expr MULTIPLY expr                                                    {
                                                                                printf("expr -> expr * expr\n");
                                                                                $1 = as_value($1, yylineno);
                                                                                $3 = as_value($3, yylineno);

                                                                                $$ = newexpr(arithexpr_e);
                                                                                $$->sym = newTemp();

                                                                                emit(mul, $1, $3, $$, 0, yylineno);
                                                                            }
    | expr DIVIDE expr                                                      {
                                                                                printf("expr -> expr / expr\n");
                                                                                $1 = as_value($1, yylineno);
                                                                                $3 = as_value($3, yylineno);

                                                                                $$ = newexpr(arithexpr_e);
                                                                                $$->sym = newTemp();

                                                                                emit(op_div, $1, $3, $$, 0, yylineno);
                                                                            }
    | expr PERCENT expr                                                     {
                                                                                printf("expr -> expr %% expr\n");
                                                                                $1 = as_value($1, yylineno);
                                                                                $3 = as_value($3, yylineno);

                                                                                $$ = newexpr(arithexpr_e);
                                                                                $$->sym = newTemp();

                                                                                emit(mod, $1, $3, $$, 0, yylineno);
                                                                            }
    | expr GREATER expr                                                     {
                                                                                printf("expr -> expr > expr\n");
                                                                                $1 = as_value($1, yylineno);
                                                                                $3 = as_value($3, yylineno);

                                                                                $$ = newexpr(boolexpr_e);
                                                                                $$->sym = newTemp();

                                                                                $$->trueList = newBackpatchList(nextQuadLabel());
                                                                                emit(if_greater, $1, $3, NULL, 0, yylineno);

                                                                                $$->falseList = newBackpatchList(nextQuadLabel());
                                                                                emit(jump, NULL, NULL, NULL, 0, yylineno);
                                                                            }
    | expr GREATEREQUAL expr                                                {
                                                                                printf("expr -> expr >= expr\n");
                                                                                $1 = as_value($1, yylineno);
                                                                                $3 = as_value($3, yylineno);

                                                                                $$ = newexpr(boolexpr_e);
                                                                                $$->sym = newTemp();

                                                                                $$->trueList = newBackpatchList(nextQuadLabel());
                                                                                emit(if_greatereq, $1, $3, NULL, 0, yylineno);

                                                                                $$->falseList = newBackpatchList(nextQuadLabel());
                                                                                emit(jump, NULL, NULL, NULL, 0, yylineno);
                                                                            }
    | expr LESS expr                                                        {
                                                                                printf("expr -> expr < expr\n");
                                                                                $1 = as_value($1, yylineno);
                                                                                $3 = as_value($3, yylineno);

                                                                                $$ = newexpr(boolexpr_e);
                                                                                $$->sym = newTemp();

                                                                                $$->trueList = newBackpatchList(nextQuadLabel());
                                                                                emit(if_less, $1, $3, NULL, 0, yylineno);

                                                                                $$->falseList = newBackpatchList(nextQuadLabel());
                                                                                emit(jump, NULL, NULL, NULL, 0, yylineno);
                                                                            }
    | expr LESSEQUAL expr                                                   {
                                                                                printf("expr -> expr <= expr\n");
                                                                                $1 = as_value($1, yylineno);
                                                                                $3 = as_value($3, yylineno);

                                                                                $$ = newexpr(boolexpr_e);
                                                                                $$->sym = newTemp();

                                                                                $$->trueList = newBackpatchList(nextQuadLabel());
                                                                                emit(if_lesseq, $1, $3, NULL, 0, yylineno);

                                                                                $$->falseList = newBackpatchList(nextQuadLabel());
                                                                                emit(jump, NULL, NULL, NULL, 0, yylineno);
                                                                            }
    | expr EQUALS expr                                                      {
                                                                                printf("expr -> expr == expr\n");
                                                                                $1 = as_value($1, yylineno);
                                                                                $3 = as_value($3, yylineno);

                                                                                $$ = newexpr(boolexpr_e);
                                                                                $$->sym = newTemp();

                                                                                $$->trueList = newBackpatchList(nextQuadLabel());
                                                                                emit(if_eq, $1, $3, NULL, 0, yylineno);

                                                                                $$->falseList = newBackpatchList(nextQuadLabel());
                                                                                emit(jump, NULL, NULL, NULL, 0, yylineno);
                                                                            }
    | expr NOTEQUALS expr                                                   {
                                                                                printf("expr -> expr != expr\n");
                                                                                $1 = as_value($1, yylineno);
                                                                                $3 = as_value($3, yylineno);
                                                                            
                                                                                $$ = newexpr(boolexpr_e);
                                                                                $$->sym = newTemp();

                                                                                // needs placement on a backpatching list, full eval + additional jump for falselist
                                                                                $$->trueList = newBackpatchList(nextQuadLabel());
                                                                                emit(if_noteq, $1, $3, NULL, 0, yylineno);

                                                                                $$->falseList = newBackpatchList(nextQuadLabel());
                                                                                emit(jump, NULL, NULL, NULL, 0, yylineno);
                                                                            }
    | expr AND { $<exprValue>$ = to_bool($1, yylineno); } M expr            {
                                                                                printf("expr -> expr && expr\n");
                                                                                expr* left  = $<exprValue>3;
                                                                                expr* right = to_bool($5, yylineno);
                                                                                backpatch(left->trueList, (unsigned int)$<exprValue>4->numConst);
                                                                                $$ = newexpr(boolexpr_e);
                                                                                $$->sym = newTemp();
                                                                                $$->trueList  = right->trueList;
                                                                                $$->falseList = mergeBackpatchLists(left->falseList, right->falseList);
                                                                            }
    | expr OR  { $<exprValue>$ = to_bool($1, yylineno); } M expr            {
                                                                                printf("expr -> expr || expr\n");
                                                                                expr* left  = $<exprValue>3;
                                                                                expr* right = to_bool($5, yylineno);
                                                                                backpatch(left->falseList, (unsigned int)$<exprValue>4->numConst);
                                                                                $$ = newexpr(boolexpr_e);
                                                                                $$->sym = newTemp();
                                                                                $$->trueList  = mergeBackpatchLists(left->trueList, right->trueList);
                                                                                $$->falseList = right->falseList;
                                                                            }
    | term                                                                  { printf("expr -> term\n"); $$ = $1; }
    ;

term
    : LEFTPAREN expr RIGHTPAREN                                             { 
                                                                                printf("term -> (expr)\n");  
                                                                                $$ = $2;
                                                                            }
    | SUBTRACT expr %prec UMINUS                                            {
                                                                                printf("term -> -expr\n");
                                                                                $2 = as_value($2, yylineno);
                                                                            
                                                                                $$ = newexpr(arithexpr_e);
                                                                                $$->sym = newTemp();
                                                                            
                                                                                emit(uminus, $2, NULL, $$, 0, yylineno);
                                                                            }
    | NOT expr                                                              {
                                                                                printf("term -> !expr\n");
                                                                                $2 = to_bool($2, yylineno);

                                                                                $$ = newexpr(boolexpr_e);
                                                                                $$->sym = newTemp();
                                                                                $$->trueList  = $2->falseList;
                                                                                $$->falseList = $2->trueList;
                                                                            }
    | PLUSPLUS lvalue                                                       {
                                                                                printf("term -> ++lvalue\n");
                                                                                struct expr * one_const = newexpr(constnum_e);
                                                                                one_const->numConst = 1;

                                                                                $$ = newexpr(assignexpr_e);
                                                                                $$->sym = newTemp();

                                                                                if ($2->type == tableitem_e) {
                                                                                    struct expr * val = emit_iftableitem($2, yylineno);
                                                                                    emit(add, val, one_const, val, 0, yylineno);
                                                                                    emit(tablesetelem, $2->index, val, $2, 0, yylineno);
                                                                                    emit(assign, val, NULL, $$, 0, yylineno);
                                                                                } else {
                                                                                    emit(add, $2, one_const, $2, 0, yylineno);
                                                                                    emit(assign, $2, NULL, $$, 0, yylineno);
                                                                                }
                                                                            }
    | lvalue PLUSPLUS                                                       {
                                                                                printf("term -> lvalue++\n");
                                                                                struct expr * one_const = newexpr(constnum_e);
                                                                                one_const->numConst = 1;

                                                                                $$ = newexpr(var_e);
                                                                                $$->sym = newTemp();

                                                                                if ($1->type == tableitem_e) {
                                                                                    struct expr * val = emit_iftableitem($1, yylineno);
                                                                                    emit(assign, val, NULL, $$, 0, yylineno);
                                                                                    emit(add, val, one_const, val, 0, yylineno);
                                                                                    emit(tablesetelem, $1->index, val, $1, 0, yylineno);
                                                                                } else {
                                                                                    emit(assign, $1, NULL, $$, 0, yylineno);
                                                                                    emit(add, $1, one_const, $1, 0, yylineno);
                                                                                }
                                                                            }
    | MINUSMINUS lvalue                                                     {
                                                                                printf("term -> --lvalue\n");
                                                                                struct expr * one_const = newexpr(constnum_e);
                                                                                one_const->numConst = 1;

                                                                                $$ = newexpr(assignexpr_e);
                                                                                $$->sym = newTemp();

                                                                                if ($2->type == tableitem_e) {
                                                                                    struct expr * val = emit_iftableitem($2, yylineno);
                                                                                    emit(sub, val, one_const, val, 0, yylineno);
                                                                                    emit(tablesetelem, $2->index, val, $2, 0, yylineno);
                                                                                    emit(assign, val, NULL, $$, 0, yylineno);
                                                                                } else {
                                                                                    emit(sub, $2, one_const, $2, 0, yylineno);
                                                                                    emit(assign, $2, NULL, $$, 0, yylineno);
                                                                                }
                                                                            }
    | lvalue MINUSMINUS                                                     {
                                                                                printf("term -> lvalue--\n");
                                                                                struct expr * one_const = newexpr(constnum_e);
                                                                                one_const->numConst = 1;

                                                                                $$ = newexpr(var_e);
                                                                                $$->sym = newTemp();

                                                                                if ($1->type == tableitem_e) {
                                                                                    struct expr * val = emit_iftableitem($1, yylineno);
                                                                                    emit(assign, val, NULL, $$, 0, yylineno);
                                                                                    emit(sub, val, one_const, val, 0, yylineno);
                                                                                    emit(tablesetelem, $1->index, val, $1, 0, yylineno);
                                                                                } else {
                                                                                    emit(assign, $1, NULL, $$, 0, yylineno);
                                                                                    emit(sub, $1, one_const, $1, 0, yylineno);
                                                                                }
                                                                            }
    | primary                                                               {
                                                                                printf("term -> primary\n");
                                                                                $$ = $1;
                                                                            }
    ;

assignexpr
    : lvalue ASSIGN expr                                                    {
                                                                                if ($1->type == programfunc_e || $1->type == libraryfunc_e) {
                                                                                    fprintf(stderr, "Error: Cannot assign to function '%s'.\n", $1->sym->value.funcVal->name);
                                                                                }

                                                                                $3 = as_value($3, yylineno);

                                                                                // multiplex between variable and table element as assignment targets
                                                                                if ($1->type == tableitem_e) {
                                                                                    emit(tablesetelem, $1->index, $3, $1, 0, yylineno);
                                                                                } else {
                                                                                    emit(assign, $3, NULL, $1, 0, yylineno);
                                                                                }

                                                                                $$ = newexpr(assignexpr_e);
                                                                                $$->sym = newTemp();
                                                                                emit(assign, $3, NULL, $$, 0, yylineno);
                                                                            }
    ;

primary
    : lvalue                                                                {
                                                                                printf("primary -> lvalue\n"); 
                                                                                $$ = $1;
                                                                            }
    | call                                                                  {
                                                                                printf("primary -> call\n");
                                                                                $$ = $1;
                                                                            }
    | objectdef                                                             {
                                                                                printf("primary -> objectdef\n");
                                                                                $$ = $1;
                                                                            }
    | LEFTPAREN funcdef RIGHTPAREN                                          {
                                                                                printf("primary -> (funcdef)\n"); 
                                                                                $$ = $2;
                                                                            }
    | const                                                                 { 
                                                                                printf("primary -> const\n");
                                                                                $$ = $1;
                                                                            }
    ;

lvalue
    : ID                                                                    {
                                                                              printf("lvalue -> ID\n");
                                                                              SymbolTableEntry *entry = alpha_sym_lookup(alpha_symTable, $1->content, scope);
                                                                              unsigned int entry_scope;

                                                                              if (entry != NULL && entry->type != LIBFUNC && entry->type != USERFUNC) {
                                                                                if (entry->type == GLOBAL_VAR) {
                                                                                  entry_scope = 0;
                                                                                } else {
                                                                                  entry_scope = entry->value.varVal->scope;
                                                                                }
                                                                                if (entry_scope != 0 && entry_scope < scope_stack[stack_top]) {
                                                                                  fprintf(stderr, "Error: Variable '%s' is not accessible in the current scope.\n", $1->content);
                                                                                  entry = NULL;
                                                                                }
                                                                              }
                                                                              if (entry == NULL) {
                                                                                if (is_builtin_id($1->content)) {
                                                                                  fprintf(stderr, "Error: Identifier '%s' is a built-in function and cannot be used as a variable.\n", $1->content);
                                                                                } else {
                                                                                  if (scope == 0) {
                                                                                    alpha_sym_insert(alpha_symTable, $1->content, scope, yylineno, GLOBAL_VAR);
                                                                                  } else {
                                                                                    alpha_sym_insert(alpha_symTable, $1->content, scope, yylineno, LOCAL_VAR);
                                                                                  }
                                                                                  entry = alpha_sym_lookup(alpha_symTable, $1->content, scope);
                                                                                }
                                                                              }
                                                                              $$ = sym_entry_to_expr(entry);
                                                                            }
    | LOCAL ID                                                              {
                                                                              printf("lvalue -> local ID\n");
                                                                              SymbolTableEntry *entry = alpha_sym_lookup(alpha_symTable, $2->content, scope);
                                                                              bool in_scope = false;
                                                                              unsigned int entry_scope;

                                                                              if (entry != NULL) {
                                                                                if (entry->type == USERFUNC || entry->type == LIBFUNC) {
                                                                                  entry_scope = entry->value.funcVal->scope;
                                                                                } else {
                                                                                  if (entry->type == GLOBAL_VAR) {
                                                                                    entry_scope = 0;
                                                                                  } else {
                                                                                    entry_scope = entry->value.varVal->scope;
                                                                                  }
                                                                                }
                                                                                if (entry_scope == scope) {
                                                                                   in_scope = true;
                                                                                }
                                                                              }

                                                                              if (is_builtin_id($2->content)) {
                                                                                if (scope > 0) {
                                                                                    fprintf(stderr, "Error: Collision with library function '%s'.\n", $2->content);
                                                                                    entry = NULL;
                                                                                } else {
                                                                                    entry = alpha_sym_lookup(alpha_symTable, $2->content, 0);
                                                                                }
                                                                              } else {
                                                                                if (!in_scope) {
                                                                                    alpha_sym_insert(alpha_symTable, $2->content, scope, yylineno, LOCAL_VAR);
                                                                                }
                                                                                entry = alpha_sym_lookup(alpha_symTable, $2->content, scope);
                                                                              }
                                                                              $$ = sym_entry_to_expr(entry);
                                                                            }
    | DOUBLECOLONS ID                                                       {
                                                                              printf("lvalue -> ::ID\n");
                                                                              SymbolTableEntry *entry = alpha_sym_lookup(alpha_symTable, $2->content, 0);
                                                                              if (entry == NULL) {
                                                                                fprintf(stderr, "Error: Global '%s' not found.\n", $2->content);
                                                                              }
                                                                              $$ = sym_entry_to_expr(entry);
                                                                            }
    | member                                                                {
                                                                              printf("lvalue -> member\n");
                                                                              $$ = $1;
                                                                            }
    ;

member
    : lvalue DOT ID                                                         { 
                                                                                printf("member -> lvalue.ID\n"); 
                                                                                $$ = newexpr(tableitem_e);
                                                                                $1 = emit_iftableitem($1, yylineno);
                                                                                $$->sym = $1->sym;
                                                                                $$->index = newexpr(conststring_e);
                                                                                $$->index->strConst = $3->content;
                                                                            }
    | lvalue LEFTSQUARE expr RIGHTSQUARE                                    {
                                                                                printf("member -> lvalue[expr]\n");
                                                                                $$ = newexpr(tableitem_e);
                                                                                $1 = emit_iftableitem($1, yylineno);
                                                                                $$->sym = $1->sym;
                                                                                $$->index = as_value($3, yylineno);
                                                                            }
    | call DOT ID                                                           { 
                                                                                printf("member -> call.ID\n"); 
                                                                                $$ = newexpr(tableitem_e);
                                                                                $$->sym = $1->sym;
                                                                                $$->index = newexpr(conststring_e);
                                                                                $$->index->strConst = $3->content;
                                                                            }
    | call LEFTSQUARE expr RIGHTSQUARE                                      {
                                                                                printf("member -> call[expr]\n");
                                                                                $$ = newexpr(tableitem_e);
                                                                                $$->sym = $1->sym;
                                                                                $$->index = as_value($3, yylineno);
                                                                            }
    ;

call
    : call LEFTPAREN elist RIGHTPAREN                                       {
                                                                                printf("call -> call(elist)\n");
                                                                                struct expr * reved_args = reverse_arg_list($3);

                                                                                while (reved_args != NULL) {
                                                                                    emit(param, reved_args, NULL, NULL, 0, yylineno);
                                                                                    reved_args = reved_args->next;
                                                                                }

                                                                                emit(call, $1, NULL, NULL, 0, yylineno);

                                                                                $$ = newexpr(var_e);
                                                                                $$->sym = newTemp();
                                                                                emit(getretval, NULL, NULL, $$, 0, yylineno);
                                                                            }
    | lvalue callsuffix                                                     {
                                                                                printf("call -> lvalue callsuffix\n");
                                                                                $1 = emit_iftableitem($1, yylineno);

                                                                                if ($2->method == methodcall_m) {
                                                                                    // make a copy of parent to be placed as first argument
                                                                                    struct expr * this_copy = malloc(sizeof(struct expr));
                                                                                    memcpy(this_copy, $1, sizeof(struct expr));

                                                                                    struct expr * index_expr = newexpr(conststring_e);
                                                                                    index_expr->strConst = $2->name;

                                                                                    struct expr* method = newexpr(tableitem_e);
                                                                                    method->sym = $1->sym;
                                                                                    method->index = index_expr;
                                                                                    $1 = emit_iftableitem(method, yylineno);

                                                                                    this_copy->next = NULL;
                                                                                    if ($2->elist != NULL) {
                                                                                        struct expr* elist_iter = $2->elist;
                                                                                        while (elist_iter->next != NULL) {
                                                                                            elist_iter = elist_iter->next;
                                                                                        }
                                                                                        elist_iter->next = this_copy;
                                                                                    } else {
                                                                                        $2->elist = this_copy;
                                                                                    }

                                                                                    // $2->elist = this_copy;
                                                                                } 

                                                                                struct expr * reved_args = $2->elist;

                                                                                while (reved_args != NULL) {
                                                                                    emit(param, reved_args, NULL, NULL, 0, yylineno);
                                                                                    reved_args = reved_args->next;
                                                                                }

                                                                                emit(call, $1, NULL, NULL, 0, yylineno);

                                                                                $$ = newexpr(var_e);
                                                                                $$->sym = newTemp();
                                                                                emit(getretval, NULL, NULL, $$, 0, yylineno);

                                                                            }
    | LEFTPAREN funcdef RIGHTPAREN LEFTPAREN elist RIGHTPAREN               {
                                                                                printf("call -> (funcdef)(elist)\n");
                                                                                struct expr * reved_args = reverse_arg_list($5);

                                                                                while (reved_args != NULL) {
                                                                                    emit(param, reved_args, NULL, NULL, 0, yylineno);
                                                                                    reved_args = reved_args->next;
                                                                                }

                                                                                emit(call, $2, NULL, NULL, 0, yylineno);

                                                                                $$ = newexpr(var_e);
                                                                                $$->sym = newTemp();
                                                                                emit(getretval, NULL, NULL, $$, 0, yylineno);
                                                                            }
    ;

callsuffix
    : normcall                                                              { printf("callsuffix -> normcall\n"); $$ = $1; }
    | methodcall                                                            { printf("callsuffix -> methodcall\n"); $$ = $1; }
    ;

normcall
    : LEFTPAREN elist RIGHTPAREN                                            { 
                                                                                printf("normcall -> (elist)\n");
                                                                                $$ = malloc(sizeof(struct call_t));
                                                                                $$->method = normcall_m;
                                                                                $$->name = NULL;
                                                                                $$->elist = reverse_arg_list($2);
                                                                            }
    ;

methodcall
    : DOUBLEDOTS ID LEFTPAREN elist RIGHTPAREN                              { 
                                                                                printf("methodcall -> ..ID(elist)\n"); 
                                                                                $$ = malloc(sizeof(struct call_t));
                                                                                $$->method = methodcall_m;
                                                                                $$->name = $2->content;
                                                                                $$->elist = reverse_arg_list($4);
                                                                            }
    ;

elist
    : expr elist2                                                           {
                                                                                printf("elist -> expr elist2\n");
                                                                                $1 = as_value($1, yylineno);
                                                                                $$ = $1;
                                                                                $$->next = $2;
                                                                            }
    |                                                                       {
                                                                                printf("elist -> empty\n");
                                                                                $$ = NULL;
                                                                            }
    ;

elist2
    : COMMA expr elist2                                                     {
                                                                                printf("elist2 -> , expr elist2\n");
                                                                                $2 = as_value($2, yylineno);
                                                                                $$ = $2;
                                                                                $$->next = $3;
                                                                            }
    |                                                                       {
                                                                                printf("elist2 -> empty\n");
                                                                                $$ = NULL;
                                                                            }
    ;

objectdef
    : LEFTSQUARE elist RIGHTSQUARE                                          { 
                                                                                printf("objectdef -> [elist]\n"); 

                                                                                struct expr* listHook = $2, *key;
                                                                                int i = 0;

                                                                                $$ = newexpr(newtable_e);
                                                                                $$->sym = newTemp();

                                                                                emit(tablecreate, NULL, NULL, $$, 0, yylineno);

                                                                                while(listHook != NULL) {
                                                                                    key = newexpr(constnum_e);
                                                                                    key->numConst = i++;

                                                                                    struct expr* value = as_value(listHook, yylineno);

                                                                                    emit(tablesetelem, key, value, $$, 0, yylineno);

                                                                                    listHook = listHook->next;
                                                                                }
                                                                            }
    | LEFTSQUARE indexed RIGHTSQUARE                                        { 
                                                                                printf("objectdef -> [elist]\n"); 

                                                                                struct expr* listHook = $2;

                                                                                $$ = newexpr(newtable_e);
                                                                                $$->sym = newTemp();

                                                                                emit(tablecreate, NULL, NULL, $$, 0, yylineno);

                                                                                while(listHook != NULL) {
                                                                                    struct expr* index = as_value(listHook->index, yylineno);
                                                                                    struct expr* value = as_value(listHook, yylineno);

                                                                                    emit(tablesetelem, index, value, $$, 0, yylineno);

                                                                                    listHook = listHook->next;
                                                                                }
                                                                            }
    ;

indexed
    : indexedelem indexed2                                                  {
                                                                                printf("indexed -> indexedelem indexed2\n");
                                                                                $$ = $1;
                                                                                $$->next = $2;
                                                                            }
    ;

indexed2
    : COMMA indexedelem indexed2                                            {
                                                                                printf("indexed2 -> indexedelem indexed2\n");
                                                                                $$ = $2;
                                                                                $$->next = $3;
                                                                            }
    |                                                                       {
                                                                                printf("indexe2 -> empty\n");
                                                                                $$ = NULL;
                                                                            }
    ;

indexedelem
    : LEFTBRACE expr COLON expr RIGHTBRACE                                  {
                                                                                printf("indexedelem -> {expr : expr}\n");
                                                                                $4 = as_value($4, yylineno);
                                                                                $$ = $4;
                                                                                $$->index = as_value($2, yylineno);
                                                                            }
    ;

block
    : LEFTBRACE {scope++;} stmt2 RIGHTBRACE                                 {
                                                                                alpha_sym_hide(alpha_symTable, scope);
                                                                                scope--;
                                                                                printf("block -> {stmt2}\n");
                                                                                $$ = $3;
                                                                            }
    ;

funcdef
    : FUNCTION ID {
        if (is_builtin_id($2->content)) {
            fprintf(stderr, "Error: Collision with library function '%s'.\n", $2->content);
        } else {
            bool inserted = alpha_sym_insert(alpha_symTable, $2->content, scope, yylineno, USERFUNC);
            if (!inserted) {
                fprintf(stderr, "Error: Redeclaration of '%s' as function.\n", $2->content);
            }
        }
        SymbolTableEntry *entry = alpha_sym_lookup(alpha_symTable, $2->content, scope);
        struct expr* sym_entry_wrapper = newexpr(programfunc_e);
        if (!entry) yyerror("Cannot find identified function symtable entry");
        sym_entry_wrapper->sym = entry;
        emit(funcstart, NULL, NULL, sym_entry_wrapper, 0, yylineno);
        $<exprValue>$ = sym_entry_wrapper;
      } LEFTPAREN {
        scope_stack[++stack_top] = scope + 1;
        function_depth++;
        loop_start_stack[function_depth] = loop_depth;
        loop_depth = 0;
        enterScopeSpace();
        resetFormalArgOffset();
      } idlist RIGHTPAREN {
        enterScopeSpace();
        resetFunctionLocalOffset();
      } block                                                             {
                                                                                printf("funcdef -> function ID(idlist) block\n");
                                                                                emit(funcend, NULL, NULL, $<exprValue>3, 0, yylineno);
                                                                                exitScopeSpace();
                                                                                exitScopeSpace();
                                                                                stack_top--;
                                                                                loop_depth = loop_start_stack[function_depth];
                                                                                function_depth--;
                                                                                $$ = $<exprValue>3;
                                                                            }
    | FUNCTION {
        char *anonymous_func_name = (char *)malloc(8 * sizeof(char));
        snprintf(anonymous_func_name, 8, "$%d", anonymous_func_count++);
        alpha_sym_insert(alpha_symTable, anonymous_func_name, scope, yylineno, USERFUNC);
        
        SymbolTableEntry *entry = alpha_sym_lookup(alpha_symTable, anonymous_func_name, scope);
        free(anonymous_func_name);

        expr* sym_entry_wrapper = newexpr(programfunc_e);
        if (!entry) yyerror("Cannot find anonymous function symtable entry");
        sym_entry_wrapper->sym = entry;
        emit(funcstart, NULL, NULL, sym_entry_wrapper, 0, yylineno);

        $<exprValue>$ = sym_entry_wrapper;
      } LEFTPAREN {
        scope_stack[++stack_top] = scope + 1;
        function_depth++;
        loop_start_stack[function_depth] = loop_depth;
        loop_depth = 0;
        enterScopeSpace();
        resetFormalArgOffset();
      } idlist RIGHTPAREN {
        enterScopeSpace();
        resetFunctionLocalOffset();
      } block                                                               {
                                                                              printf("funcdef -> function(idlist) block\n");
                                                                              emit(funcend, NULL, NULL, $<exprValue>2, 0, yylineno);
                                                                              exitScopeSpace();
                                                                              exitScopeSpace();
                                                                              stack_top--;
                                                                              loop_depth = loop_start_stack[function_depth];
                                                                              function_depth--;
                                                                              $$ = $<exprValue>2;
                                                                            }
    ;

const
    : INT                                                                   {
                                                                                printf("const -> int\n");
                                                                                char * endptr = NULL;
                                                                                $$ = newexpr(constnum_e);
                                                                                if (endptr != $1->content) $$->numConst = (double)strtol($1->content, &endptr, 10);
                                                                            }
    | REAL                                                                  {
                                                                                printf("const -> real\n");
                                                                                char * endptr = NULL;
                                                                                $$ = newexpr(constnum_e);
                                                                                if (endptr != $1->content) $$->numConst = (double)strtod($1->content, &endptr);
                                                                            }
    | STRING                                                                {
                                                                                printf("const -> string\n");
                                                                                $$ = newexpr(conststring_e);
                                                                                $$->strConst = $1->content;
                                                                            }
    | NIL                                                                   {
                                                                                printf("const -> nil\n");
                                                                                $$ = newexpr(nil_e);
                                                                            }
    | TRUE                                                                  {
                                                                                printf("const -> true\n");
                                                                                $$ = newexpr(constbool_e);
                                                                                $$->boolConst = 1;
                                                                            }
    | FALSE                                                                 {
                                                                                printf("const -> false\n");
                                                                                $$ = newexpr(constbool_e);
                                                                                $$->boolConst = 0;
                                                                            }
    ;

idlist
    : ID {
        if (is_builtin_id($1->content)) {
            fprintf(stderr, "Error: Collision with library function '%s'.\n", $1->content);
        } else {
            bool inserted = alpha_sym_insert(alpha_symTable, $1->content, scope+1, yylineno, FORMAL_ARG);
            if (!inserted) {
                fprintf(stderr, "Error: Redeclaration of '%s' as formal argument.\n", $1->content);
            }
        }
      } idlist2                                                             { printf("idlist -> ID idlist2\n"); }
    |                                                                       { printf("idlist -> empty\n"); }
    ;

idlist2
    : COMMA ID {
        if (is_builtin_id($2->content)) {
            fprintf(stderr, "Error: Collision with library function '%s'.\n", $2->content);
        } else {
            bool inserted = alpha_sym_insert(alpha_symTable, $2->content, scope+1, yylineno, FORMAL_ARG);
            if (!inserted) {
                fprintf(stderr, "Error: Redeclaration of '%s' as formal argument.\n", $2->content);
            }
        }
      } idlist2                                                             { printf("idlist2 -> ID idlist2\n"); }
    |                                                                       { printf("idlist2 -> empty\n"); }
    ;

M
    : /* empty */                                                           {
                                                                                $$ = newexpr(constnum_e);
                                                                                $$->numConst = nextQuadLabel();
                                                                            }
    ;

ifprefix
    : IF LEFTPAREN expr RIGHTPAREN {
        $$ = to_bool($3, yylineno);
        backpatch($$->trueList, nextQuadLabel());
    }
    ;

ifstmt
    : ifprefix stmt %prec IF {
        printf("ifstmt -> if(expr) stmt\n");
        backpatch($1->falseList, nextQuadLabel());
        $$ = $2;
    }
    | ifprefix stmt ELSE {
        $<exprValue>$ = newexpr(constnum_e);
        $<exprValue>$->numConst = nextQuadLabel();
        emit(jump, NULL, NULL, NULL, 0, yylineno);
        backpatch($1->falseList, nextQuadLabel());
    } stmt {
        printf("ifstmt -> if(expr) stmt else stmt\n");
        setBackpatchLabel((unsigned int)$<exprValue>4->numConst, nextQuadLabel());
        $$ = newstmt();
        $$->breakList = mergeBackpatchLists($2->breakList, $5->breakList);
        $$->contList = mergeBackpatchLists($2->contList, $5->contList);
    }
    ;

whilestmt
    : WHILE LEFTPAREN {
        loop_depth++;
        $<exprValue>$ = newexpr(constnum_e);
        $<exprValue>$->numConst = nextQuadLabel();
    } expr {
        $<exprValue>$ = to_bool($4, yylineno);
        backpatch($<exprValue>$->trueList, nextQuadLabel());
    } RIGHTPAREN stmt                       {
                                                printf("whilestmt -> while(expr) stmt\n");
                                                emit(jump, NULL, NULL, NULL, (unsigned)$<exprValue>3->numConst, yylineno);
                                                backpatch($<exprValue>5->falseList, nextQuadLabel());
                                                backpatch($7->breakList, nextQuadLabel());
                                                backpatch($7->contList, (unsigned)$<exprValue>3->numConst);
                                                loop_depth--;
                                                $$ = newstmt();
                                            }
    ;

forstmt
    : FOR LEFTPAREN elist SEMICOLON {
        // $5 = loop_start (where post-iter jumps back to)
        loop_depth++;
        $<exprValue>$ = newexpr(constnum_e);
        $<exprValue>$->numConst = nextQuadLabel();
    } expr {
        // $7 = bool form of condition; carries trueList/falseList
        $<exprValue>$ = to_bool($6, yylineno);
    } SEMICOLON {
        // $9 = post-iter elist start (continue jumps here)
        $<exprValue>$ = newexpr(constnum_e);
        $<exprValue>$->numConst = nextQuadLabel();
    } elist RIGHTPAREN {
        // post-iter jumps back to loop_start; body comes next
        emit(jump, NULL, NULL, NULL, (unsigned)$<exprValue>5->numConst, yylineno);
        backpatch($<exprValue>7->trueList, nextQuadLabel());
    } stmt                                                                  {
                                                                                printf("forstmt -> for(elist; expr; elist) stmt\n");
                                                                                emit(jump, NULL, NULL, NULL, (unsigned)$<exprValue>9->numConst, yylineno);
                                                                                backpatch($<exprValue>7->falseList, nextQuadLabel());
                                                                                backpatch($13->breakList, nextQuadLabel());
                                                                                backpatch($13->contList, (unsigned)$<exprValue>9->numConst);
                                                                                loop_depth--;
                                                                                $$ = newstmt();
                                                                            }
    ;

returnstmt
    : RETURN expr SEMICOLON                                                 {
                                                                                if (function_depth == 0) yyerror("Error: Return statement outside of function");
                                                                                $2 = as_value($2, yylineno);
                                                                                emit(ret, $2, NULL, NULL, 0, yylineno);
                                                                                $$ = newstmt();
                                                                                printf("returnstmt -> return;\n");
                                                                            }
    | RETURN SEMICOLON                                                      {
                                                                                if (function_depth == 0) yyerror("Error: Return statement outside of function");
                                                                                emit(ret, NULL, NULL, NULL, 0, yylineno);
                                                                                $$ = newstmt();
                                                                                printf("returnstmt -> return;\n");
                                                                            }
    ;

%%

void yyerror(const char *s) {
    fprintf(stderr, "Line %d: %s\n", yylineno, s);
}
