#ifndef TCODE_TARGET_H
#define TCODE_TARGET_H
#include <stdint.h>
#include "../symtable.h"
// the size by which to expand the constant tables when they run out of space
#define __TCODE_CONST_TABLE_EXPAND_SIZE 1024
#define __TCODE_INSTRUCTION_EXPAND_SIZE 1024

#include <stdio.h>
#include <stdlib.h>
#include "../quad.h"

typedef enum vmarg_t {
    global_a,
    local_a,
    formal_a,
    bool_a,
    string_a,
    number_a,
    nil_a,
    userfunc_a,
    libfunc_a,
    retval_a
} vmarg_t;

typedef enum vmopcode {
    add_v,
    sub_v,
    mul_v,
    div_v,
    mod_v,
    newtable_v,
    tablegetelem_v,
    tablesetelem_v,
    assign_v,
    nop_v,
    jump_v,
    jeq_v,
    jne_v,
    jgt_v,
    jge_v,
    jlt_v,
    jle_v,
    pusharg_v,
    call_v,
    funcenter_v,
    funcexit_v
} vmopcode;

typedef struct vmarg {
    vmarg_t type;
    unsigned val;
} vmarg;

typedef struct instruction {
    vmopcode opcode;
    vmarg result;
    vmarg arg1;
    vmarg arg2;
    unsigned srcLine;
} instruction;

typedef struct incomplete_jump {
    unsigned tinstrNo; // index of the jump instruction in the t-code array
    /**
     * the label (quad index) of the i-code instruction to jump to. used for indexing
     * the i-code quads to extract t-address at backpatch time
     */
    unsigned iaddress;
    struct incomplete_jump *next;
} incomplete_jump;

extern double * _numConstTable;
extern char ** _stringConstTable;
extern char ** _namedLibfuncTable;
extern Function * _userFuncTable;

extern unsigned _numConstTableSize,
            _stringConstTableSize,
            _namedLibfuncTableSize,
            _userFuncTableSize;

unsigned consts_newstring(char *s);
unsigned consts_newnumber(double n);
unsigned libfuncs_newused(const char *s);
unsigned userfuncs_newfunc(SymbolTableEntry *sym);
void make_operand(expr* e, vmarg* arg);
void write_binary_file(const char *filename);
void write_text_file(const char *filename);

#endif
