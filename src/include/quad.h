#ifndef QUAD_H
#define QUAD_H

#include "symtable.h"
#include <stdio.h>

typedef enum iopcode {
  assign,
  add,
  sub,
  mul,
  op_div,
  mod,
  uminus,
  op_and,
  op_or,
  op_not,
  if_eq,
  if_noteq,
  if_lesseq,
  if_greatereq,
  if_less,
  if_greater,
  jump,
  call,
  param,
  ret,
  getretval,
  funcstart,
  funcend,
  tablecreate,
  tablegetelem,
  tablesetelem
} iopcode;

typedef enum expr_t {
  var_e,
  tableitem_e,
  programfunc_e,
  libraryfunc_e,
  arithexpr_e,
  boolexpr_e,
  assignexpr_e,
  newtable_e,
  constnum_e,
  constbool_e,
  conststring_e,
  nil_e
} expr_t;

typedef enum call_method { normcall_m, methodcall_m } call_method;

typedef struct expr {
  expr_t type;
  SymbolTableEntry* sym;
  struct expr* index;
  double numConst;
  char* strConst;
  unsigned char boolConst;
  struct expr* next;
  int falseList;
  int trueList;
} expr;

typedef struct stmt_t {
  int breakList;
  int contList;
} stmt_t;

typedef struct call_t {
  expr* elist;
  call_method method;
  char* name;
} call_t;

typedef struct quad {
  iopcode op;
  expr* result;
  expr* arg1;
  expr* arg2;
  unsigned label;
  unsigned line;
  /**
   * t-code address assigned at generation time. used at second pass (t-code) for backpatching
   * incomplete jumps as we dont know where each i-code quad will end up in t-code
   */
  size_t taddress;
} quad;

extern quad* quads;
extern unsigned total;
extern unsigned int currQuad;
extern unsigned int tempCounter;

void enterScopeSpace(void);
void exitScopeSpace(void);
void resetFunctionLocalOffset(void);
void resetFormalArgOffset(void);
scopeSpace getScopeSpace(void);
unsigned int getOffset(void);
char* newTempName(void);
void resetTemp(void);
expr* newexpr(expr_t t);
stmt_t* newstmt(void);
void freeStmts(void);
SymbolTableEntry* newTemp(void);
void emit(iopcode op, expr* arg1, expr* arg2, expr* result, unsigned label,
          unsigned line);
expr* emit_iftableitem(expr* e, int line);
expr* to_bool(expr* e, int line);
expr* bool_to_value(expr* b, int line);
expr* as_value(expr* e, int line);
void expand(void);
unsigned int nextQuadLabel(void);
void setBackpatchLabel(unsigned int quadNo, unsigned label);
int newBackpatchList(int label);
int mergeBackpatchLists(int list1, int list2);
void backpatch(int list, unsigned label);
void printExpr(expr* e);
void printQuads(void);
struct expr* reverse_arg_list(struct expr* list);
struct expr* sym_entry_to_expr(SymbolTableEntry* sym_entry);
#endif
