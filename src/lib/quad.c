#include "../include/quad.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define EXPAND_SIZE 1024
#define CURR_SIZE (total * sizeof(quad))
#define NEW_SIZE (EXPAND_SIZE * sizeof(quad) + CURR_SIZE)

quad* quads = (quad*)0;
unsigned total = 0; // total number of quads
unsigned int currQuad = 0; // next quad to be emitted
unsigned int tempCounter = 0; // counter for temporary variable names
unsigned int programVarOffset = 0; // offset for global variables
unsigned int functionLocalOffset = 0; // offset for local variables in functions
unsigned int formalArgOffset = 0; // offset for formal arguments in functions
unsigned int scopeSpaceCounter = 1; // counter for scope space (1 for program variables, even for formal arguments, odd for function locals)
extern int scope; // current scope level
extern int yylineno; // current line number in the source code
extern SymbolTableEntry* alpha_symTable; // the symbol table

/**
 * @usage: Call when entering a new scope space (e.g. function body or formal
 * arguments). Increments the internal scopeSpaceCounter.
 */
void enterScopeSpace(void) { ++scopeSpaceCounter; }

/**
 * @usage: Call when leaving the current scope space.
 *          Decrements the internal scopeSpaceCounter; aborts on underflow.
 */
void exitScopeSpace(void) {
  if (scopeSpaceCounter == 0) {
    fprintf(stderr, "Error: scope space counter underflow.\n");
    exit(EXIT_FAILURE);
  }
  --scopeSpaceCounter;
}

/**
 * @usage: Call at the start of a new function to reset local variable offset to
 * 0.
 */
void resetFunctionLocalOffset(void) { functionLocalOffset = 0; }

/**
 * @usage: Call before processing a new function's formal argument list to reset
 *          the formal argument offset to 0.
 */
void resetFormalArgOffset(void) { formalArgOffset = 0; }

/**
 * @usage: Query the current scope space (programVar, formalArg, or
 * functionLocal). Returns programVar for global scope, formalArg for even
 * counters, and functionLocal for odd counters (>1).
 */
scopeSpace getScopeSpace(void) {
  if (scopeSpaceCounter == 1) {
    return programVar;
  } else if (scopeSpaceCounter % 2 == 0) {
    return formalArg;
  } else {
    return functionLocal;
  }
}

/**
 * @usage: Obtain the next available offset for the current scope space and
 * advance the corresponding counter. Use when allocating space for a new
 * variable.
 */
unsigned int getOffset(void) {
  switch (getScopeSpace()) {
    case programVar:
      return programVarOffset++;
    case functionLocal:
      return functionLocalOffset++;
    case formalArg:
      return formalArgOffset++;
  }
  fprintf(stderr, "Error: invalid scope space.\n");
  exit(EXIT_FAILURE);
}

/**
 * @usage: Generate a fresh temporary variable name string (e.g. "_t0", "_t1").
 *          Returns a malloc'd string; caller must free when appropriate.
 *          Typically used internally by newTemp().
 */
char* newTempName(void) {
  char* name = (char*)malloc(20 * sizeof(char));
  if (name == NULL) {
    fprintf(stderr,
            "Error: could not allocate memory for temporary variable name.\n");
    exit(EXIT_FAILURE);
  }
  snprintf(name, 20, "_t%d", tempCounter++);
  return name;
}

/**
 * @usage: Reset the temporary variable counter to 0. Call between compiler
 * passes or at the start of a new compilation unit if reusing the quad
 * generator.
 */
void resetTemp(void) { tempCounter = 0; }

/**
 * @usage: Allocate and zero-initialize a new expression node of type t.
 *          Returns the new expr*. Free with free() when no longer needed.
 */
expr* newexpr(expr_t t) {
  expr* e = (expr*)malloc(sizeof(expr));
  if (e == NULL) {
    fprintf(stderr, "Error: could not allocate memory for expression.\n");
    exit(EXIT_FAILURE);
  }
  memset(e, 0, sizeof(expr));
  e->type = t;
  e->sym = NULL;
  e->index = NULL;
  e->numConst = 0;
  e->strConst = NULL;
  e->boolConst = 0;
  e->next = NULL;
  return e;
}

typedef struct stmt_node {
  stmt_t stmt;
  struct stmt_node* next;
} stmt_node;

static stmt_node* stmt_pool = NULL;

stmt_t* newstmt(void) {
  stmt_node* n = (stmt_node*)malloc(sizeof(stmt_node));
  if (n == NULL) {
    fprintf(stderr, "Error: could not allocate memory for statement.\n");
    exit(EXIT_FAILURE);
  }
  memset(&n->stmt, 0, sizeof(stmt_t));
  n->next = stmt_pool;
  stmt_pool = n;
  return &n->stmt;
}

void freeStmts(void) {
  while (stmt_pool != NULL) {
    stmt_node* n = stmt_pool;
    stmt_pool = n->next;
    free(n);
  }
}

/**
 * @usage: Create a new temporary variable in the symbol table (global if
 * scope==0, local otherwise). Returns the SymbolTableEntry*. Use when a quad
 * needs an implicit result variable.
 */
SymbolTableEntry* newTemp(void) {
  char* name = newTempName();
  SymbolTableEntry* entry = alpha_sym_lookup(alpha_symTable, name, scope);
  if (entry == NULL) {
    if (scope == 0) {
      alpha_sym_insert(alpha_symTable, name, scope, yylineno, GLOBAL_VAR);
    } else {
      alpha_sym_insert(alpha_symTable, name, scope, yylineno, LOCAL_VAR);
    }
    entry = alpha_sym_lookup(alpha_symTable, name, scope);
  }
  return entry;
}

/**
 * @usage: Append a new quad to the quads array.
 *          Pass NULL for unused arg1/arg2/result.
 *          Pass 0 for unused label. Pass line for source-line tracking.
 *          The array auto-expands when full.
 */
void emit(iopcode op, expr* arg1, expr* arg2, expr* result, unsigned label, unsigned line) {
  if (currQuad == total) {
    expand();
  }
  quad* q = &quads[currQuad++];
  q->op = op;
  q->arg1 = arg1;
  q->arg2 = arg2;
  q->result = result;
  q->label = label;
  q->line = line;
}

/**
 * @usage: If e is a tableitem_e, emit a tablegetelem quad to dereference it and
 *          return a new var_e expression holding the result. Otherwise return
 * e. Use this before using an expression in an operation to ensure it is a
 * plain variable.
 */
expr* emit_iftableitem(expr* e, int line) {
  if (e->type != tableitem_e) {
    return e;
  } else {
    expr* result = newexpr(var_e);
    result->sym = newTemp();
    emit(tablegetelem, e, e->index, result, 0, line);
    return result;
  }
}

/**
 * @usage: Force an arbitrary expression into short-circuit boolean form.
 *          Returns a boolexpr_e with trueList/falseList populated. If the input
 *          is already boolexpr_e, returns it unchanged. Constant booleans are
 *          lowered into a single unconditional jump on the appropriate list.
 */
expr* to_bool(expr* e, int line) {
  if (e == NULL) return NULL;
  if (e->type == boolexpr_e) return e;

  expr* b = newexpr(boolexpr_e);
  b->sym = newTemp();

  if (e->type == constbool_e) {
    if (e->boolConst) {
      b->trueList = newBackpatchList(nextQuadLabel());
      b->falseList = 0;
    } else {
      b->trueList = 0;
      b->falseList = newBackpatchList(nextQuadLabel());
    }
    emit(jump, NULL, NULL, NULL, 0, line);
    return b;
  }

  e = emit_iftableitem(e, line);

  expr* truth = newexpr(constbool_e);
  truth->boolConst = 1;

  b->trueList = newBackpatchList(nextQuadLabel());
  emit(if_eq, e, truth, NULL, 0, line);

  b->falseList = newBackpatchList(nextQuadLabel());
  emit(jump, NULL, NULL, NULL, 0, line);

  return b;
}

/**
 * @usage: Materialize a boolexpr (trueList/falseList) into a concrete value in
 *          a temp. Strictly handles boolexpr_e only; non-boolexpr inputs are
 *          returned unchanged. Use as_value() when you want the composite
 *          "dereference table element AND materialize boolean" coercion.
 */
expr* bool_to_value(expr* b, int line) {
  if (b == NULL) return NULL;
  if (b->type != boolexpr_e) return b;

  expr* result = newexpr(var_e);
  result->sym = b->sym ? b->sym : newTemp();

  expr* true_const = newexpr(constbool_e);
  true_const->boolConst = 1;
  expr* false_const = newexpr(constbool_e);
  false_const->boolConst = 0;

  backpatch(b->trueList, nextQuadLabel());
  emit(assign, true_const, NULL, result, 0, line);

  unsigned int skip = nextQuadLabel();
  emit(jump, NULL, NULL, NULL, 0, line);

  backpatch(b->falseList, nextQuadLabel());
  emit(assign, false_const, NULL, result, 0, line);

  quads[skip].label = nextQuadLabel();

  return result;
}

/**
 * @usage: Coerce an arbitrary expression into an r-value. Dereferences
 *          tableitems via tablegetelem and materializes boolexprs via the
 *          assign-true / assign-false sequence. Use this at any site that
 *          consumes an `expr` as a value (arithmetic, function arguments,
 *          table indices, return values, etc.).
 */
expr* as_value(expr* e, int line) {
  if (e == NULL) return NULL;
  e = emit_iftableitem(e, line);
  return bool_to_value(e, line);
}

/**
 * @usage: Expand the internal quads array by EXPAND_SIZE entries.
 *          Called automatically by emit() when currQuad == total.
 *          Aborts on allocation failure.
 */
void expand(void) {
  assert(total == currQuad);
  quad* p = (quad*)realloc(quads, NEW_SIZE);
  if (p != NULL) {
    quads = p;
    total += EXPAND_SIZE;
  } else {
    fprintf(stderr, "Error: could not allocate memory for quads.\n");
    exit(EXIT_FAILURE);
  }
}

/**
 * @usage: Returns the index (label) of the next quad that will be emitted.
 *          Useful for backpatching: record this label and patch it later.
 */
unsigned int nextQuadLabel(void) { return currQuad; }

/**
 * @usage: Patch an already emitted quad (or backpatch-chain head) at index
 *          quadNo to jump to `label`. Accepts both singleton and merged lists;
 *          internally delegates to backpatch() so a chain head walks the chain.
 *          Aborts only if quadNo is out of range.
 */
void setBackpatchLabel(unsigned int quadNo, unsigned label) {
  if (quadNo >= currQuad) {
    fprintf(stderr,
            "Error: quad number %u out of range in setBackpatchLabel.\n",
            quadNo);
    exit(EXIT_FAILURE);
  }
  backpatch((int)quadNo, label);
}

/**
 * @usage: Initialize a new backpatch list containing a single quad index
 * (label). Returns that index. The list is linked through the .label field of
 * quads.
 */
int newBackpatchList(int label) {
  quads[label].label = 0;
  return label;
}

/**
 * @usage: Merge two backpatch lists into one. Returns the head of the merged
 * list. Either list may be 0 (empty). Commonly used to combine jump lists from
 * different branches (e.g. if-else, loop exits).
 */
int mergeBackpatchLists(int list1, int list2) {
  if (!list1) {
    return list2;
  }
  if (!list2) {
    return list1;
  }
  int temp = list1;
  while (quads[temp].label != 0) {
    temp = quads[temp].label;
  }
  quads[temp].label = list2;
  return list1;
}

/**
 * @usage: Walk a backpatch list and set the .label field of each quad to the
 *          given target label. Call once the target address is known (e.g.
 * after emitting the next statement in an if/while block).
 */
void backpatch(int list, unsigned label) {
  int temp;

  while (list) {
    temp = quads[list].label;
    quads[list].label = label;
    list = temp;
  }
}

/**
 * @usage: Print the string representation of an expression to stdout.
 *          Prints symbol names, numeric constants, boolean constants, strings,
 *          or nil depending on the expression type.
 */
void printExpr(expr* e) {
  if (e == NULL) {  // No expression to print
    return;
  }

  if (e->sym != NULL) {  // Is in SymTable (we only need to print the name)
    if (e->sym->type == USERFUNC || e->sym->type == LIBFUNC) {  // Functions are printed differently
      printf("%s", e->sym->value.funcVal->name);
      return;
    } else {
      printf("%s", e->sym->value.varVal->name);
      return;
    }
  }
  if (e->type == constnum_e) {  // Constants are printed as they are
    printf("%g", e->numConst);
  } else if (e->type == constbool_e) {
    printf("%s", e->boolConst ? "'true'" : "'false'");
  } else if (e->type == conststring_e) {
    printf("\"%s\"", e->strConst);
  } else if (e->type == nil_e) {
    printf("nil");
  }
}

/**
 * @usage: Print the entire quad table to stdout in a tabular format.
 *          Call after code generation is complete for debugging or inspection.
 */
void printQuads(void) {
  int QuadCounter;

  printf("\nquad#\t\t\topcode\t\t\t\tresult\t\t\targ1\t\t\targ2\t\t\tlabel\n");
  printf(
      "--------------------------------------------------------------------"
      "-----------------------------------------------------------------\n");

  for (QuadCounter = 0; QuadCounter < currQuad; QuadCounter++) {
    printf("%d:\t\t\t", QuadCounter);

    switch (quads[QuadCounter].op) {
      case assign:
        printf("assign\t\t\t\t");
        break;
      case add:
        printf("add\t\t\t\t");
        break;
      case sub:
        printf("sub\t\t\t\t");
        break;
      case mul:
        printf("mul\t\t\t\t");
        break;
      case op_div:
        printf("div\t\t\t\t");
        break;
      case mod:
        printf("mod\t\t\t\t");
        break;
      case uminus:
        printf("uminus\t\t\t\t");
        break;
      case op_and:
        printf("and\t\t\t\t");
        break;
      case op_or:
        printf("or\t\t\t\t");
        break;
      case op_not:
        printf("not\t\t\t\t");
        break;
      case if_eq:
        printf("if_eq\t\t\t\t");
        break;
      case if_noteq:
        printf("if_noteq\t\t\t\t");
        break;
      case if_lesseq:
        printf("if_lesseq\t\t\t");
        break;
      case if_greatereq:
        printf("if_greatereq\t\t\t");
        break;
      case jump:
        printf("jump\t\t\t\t");
        break;
      case if_less:
        printf("if_less\t\t\t\t");
        break;
      case if_greater:
        printf("if_greater\t\t\t");
        break;
      case call:
        printf("call\t\t\t\t");
        break;
      case param:
        printf("param\t\t\t\t");
        break;
      case ret:
        printf("ret\t");
        break;
      case getretval:
        printf("getretval\t\t\t");
        break;
      case funcstart:
        printf("funcstart\t\t\t");
        break;
      case funcend:
        printf("funcend\t\t\t\t");
        break;
      case tablecreate:
        printf("tablecreate\t\t\t");
        break;
      case tablegetelem:
        printf("tablegetelem\t\t\t");
        break;
      case tablesetelem:
        printf("tablesetelem\t\t\t");
        break;
      default:
        fprintf(stderr,
                "Warning: printQuads encountered unknown opcode %d at quad %d\n",
                (int)quads[QuadCounter].op, QuadCounter);
        printf("<unknown:%d>\t\t\t\t", (int)quads[QuadCounter].op);
        break;
    }

    printExpr(quads[QuadCounter].result);
    printf("\t\t\t");
    printExpr(quads[QuadCounter].arg1);
    printf("\t\t\t");
    printExpr(quads[QuadCounter].arg2);
    printf("\t\t\t");
    if (quads[QuadCounter].label != 0) {
      printf("%d\n", quads[QuadCounter].label);
    } else {
      printf("\n");
    }
  }
}

struct expr* reverse_arg_list(struct expr* list) {
  struct expr *rl = NULL, *current = list, *tmp = NULL;

  if (list == NULL) return NULL;

  while (current != NULL) {
    tmp = current->next;
    current->next = rl;
    rl = current;
    current = tmp;
  }

  return rl;
}

struct expr* sym_entry_to_expr(SymbolTableEntry* sym_entry) {
  struct expr* resulting_expr;

  if (sym_entry == NULL) {
    return newexpr(nil_e);
  }

  if (sym_entry->type == USERFUNC)
    resulting_expr = newexpr(programfunc_e);
  else if (sym_entry->type == LIBFUNC)
    resulting_expr = newexpr(libraryfunc_e);
  else
    resulting_expr = newexpr(var_e);

  resulting_expr->sym = sym_entry;

  return resulting_expr;
}
