#include "../../include/t_code/defs.t_code.h"
#include "../../include/symtable.h"
#include "../../include/quad.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

double * _numConstTable = NULL;
char ** _stringConstTable = NULL;
char ** _namedLibfuncTable = NULL;
Function * _userFuncTable = NULL;

unsigned _numConstTableSize = 0,
        _stringConstTableSize = 0,
        _namedLibfuncTableSize = 0,
        _userFuncTableSize = 0;

// Adds a string constant to the string constant table and returns its index.
// Avoids duplicates by reusing existing entries.
unsigned consts_newstring(char *s) {
    // initially search for a constant match to prevent duplicates
    for (unsigned i = 0; i < _stringConstTableSize; ++i) {
        if (strcmp(_stringConstTable[i], s) == 0) {
            return i;
        }
    }

    // if not found, add to table
    if (_stringConstTableSize % __TCODE_CONST_TABLE_EXPAND_SIZE == 0) {
        _stringConstTable = (char**)realloc(_stringConstTable, (_stringConstTableSize + __TCODE_CONST_TABLE_EXPAND_SIZE) * sizeof(char*));
    }
    _stringConstTable[_stringConstTableSize] = strdup(s);

    return _stringConstTableSize++;
}

// Adds a numeric constant to the number constant table and returns its index.
// Avoids duplicates by reusing existing entries.
unsigned consts_newnumber(double n) {
    // initially search for a constant match to prevent duplicates
    for (unsigned i = 0; i < _numConstTableSize; ++i) {
        if (_numConstTable[i] == n) {
            return i;
        }
    }

    // if not found, add to table
    if (_numConstTableSize % __TCODE_CONST_TABLE_EXPAND_SIZE == 0) {
        _numConstTable = (double*)realloc(_numConstTable, (_numConstTableSize + __TCODE_CONST_TABLE_EXPAND_SIZE) * sizeof(double));
    }
    _numConstTable[_numConstTableSize] = n;

    return _numConstTableSize++;
}

// Adds a library function name to the used library function table and returns its index.
// Avoids duplicates by reusing existing entries.
unsigned libfuncs_newused(const char *s) {
    // initially search for a constant match to prevent duplicates
    for (unsigned i = 0; i < _namedLibfuncTableSize; ++i) {
        if (strcmp(_namedLibfuncTable[i], s) == 0) {
            return i;
        }
    }

    // if not found, add to table
    if (_namedLibfuncTableSize % __TCODE_CONST_TABLE_EXPAND_SIZE == 0) {
        _namedLibfuncTable = (char**)realloc(_namedLibfuncTable, (_namedLibfuncTableSize + __TCODE_CONST_TABLE_EXPAND_SIZE) * sizeof(char*));
    }
    _namedLibfuncTable[_namedLibfuncTableSize] = strdup(s);

    return _namedLibfuncTableSize++;
}

// Adds a user function symbol to the user function table and returns its index.
// Avoids duplicates by matching the instruction address.
unsigned userfuncs_newfunc(SymbolTableEntry *sym) {
    // initially search for a match to prevent duplicates
    for (unsigned i = 0; i < _userFuncTableSize; ++i) {
        if (_userFuncTable[i].iaddress == sym->value.funcVal->iaddress) {
            return i;
        }
    }

    // if not found, add to table
    if (_userFuncTableSize % __TCODE_CONST_TABLE_EXPAND_SIZE == 0) {
        _userFuncTable = (Function*)realloc(_userFuncTable, (_userFuncTableSize + __TCODE_CONST_TABLE_EXPAND_SIZE) * sizeof(Function));
    }
    memcpy(&_userFuncTable[_userFuncTableSize], sym->value.funcVal, sizeof(Function));

    return _userFuncTableSize++;
}

// Converts an intermediate-code expression into a virtual machine argument.
// Sets the argument type and value based on the expression kind.
void make_operand(expr* e, vmarg* arg) {
    if (e == NULL) {
        arg->type = nil_a;
        arg->val = 0;
        return;
    }
    switch (e->type) {
        case programfunc_e:
            arg->type = userfunc_a;
            arg->val = userfuncs_newfunc(e->sym);
            break;
        case libraryfunc_e:
            arg->type = libfunc_a;
            arg->val = libfuncs_newused(e->sym->value.funcVal->name);
            break;
        case constnum_e:
            arg->type = number_a;
            arg->val = consts_newnumber(e->numConst);
            break;
        case constbool_e:
            arg->type = bool_a;
            arg->val = e->boolConst;
            break;
        case conststring_e:
            arg->type = string_a;
            arg->val = consts_newstring(e->strConst);
            break;
        case nil_e:
            arg->type = nil_a;
            arg->val = 0; // idk if this is necessary but we'll see
            break;
        case var_e:
        case tableitem_e:
        case arithexpr_e:
        case assignexpr_e:
        case boolexpr_e:
        case newtable_e: {
            if (e->sym->type == USERFUNC || e->sym->type == LIBFUNC) {
                fprintf(stderr, "[ERROR] Received function symbol in variable operand processing (sym name: %s)\n", e->sym->value.funcVal->name);
                break;
            }
            switch (e->sym->value.varVal->space) {
                case programVar:
                    arg->type = global_a;
                    break;
                case functionLocal:
                    arg->type = local_a;
                    break;
                case formalArg:
                    arg->type = formal_a;
                    break;
                default:
                    fprintf(stderr, "[ERROR] Invalid scope space for variable symbol (sym name: %s)\n", e->sym->value.varVal->name);
                    break;
            }
            arg->val = e->sym->value.varVal->offset;
            break;
        }
        default:
            break;
    }
}

void write_binary_file(const char* filename) {
    FILE* file = fopen(filename, "wb");
    if (file == NULL) {
        fprintf(stderr, "[ERROR] Failed to open file %s for writing\n", filename);
        return;
    }

    // write magic number
    unsigned magicnumber = 340200501;
    fwrite(&magicnumber, sizeof(unsigned), 1, file);
    // write string tables
    fwrite(&_stringConstTableSize, sizeof(unsigned), 1, file);
    for (unsigned i = 0; i < _stringConstTableSize; i++) {
        unsigned len = strlen(_stringConstTable[i]);
        fwrite(&len, sizeof(unsigned), 1, file);
        fwrite(_stringConstTable[i], sizeof(char), len, file);
        fwrite("\0", sizeof(char), 1, file);
    }
    // write number tables
    fwrite(&_numConstTableSize, sizeof(unsigned), 1, file);
    fwrite(_numConstTable, sizeof(double), _numConstTableSize, file);
    // write user functions table
    fwrite(&_userFuncTableSize, sizeof(unsigned), 1, file);
    for (unsigned i = 0; i < _userFuncTableSize; i++) {
        fwrite(&_userFuncTable[i].taddress, sizeof(unsigned), 1, file); // write function address
        fwrite(&_userFuncTable[i].locals, sizeof(unsigned), 1, file); // write number of locals
        unsigned len = strlen(_userFuncTable[i].name);
        fwrite(&len, sizeof(unsigned), 1, file);
        fwrite(_userFuncTable[i].name, sizeof(char), len, file); // write function name
        fwrite("\0", sizeof(char), 1, file);
    }
    // write library functions table
    fwrite(&_namedLibfuncTableSize, sizeof(unsigned), 1, file);
    for (unsigned i = 0; i < _namedLibfuncTableSize; i++) {
        unsigned len = strlen(_namedLibfuncTable[i]);
        fwrite(&len, sizeof(unsigned), 1, file);
        fwrite(_namedLibfuncTable[i], sizeof(char), len, file); // write function name
        fwrite("\0", sizeof(char), 1, file);
    }
    // write code
    extern instruction* tcode_instructions;
    extern size_t tcode_instruction_count;
    unsigned instruction_count = (unsigned)tcode_instruction_count;
    fwrite(&instruction_count, sizeof(unsigned), 1, file);
    for (size_t i = 0; i < tcode_instruction_count; i++) {
        instruction instr = tcode_instructions[i];
        unsigned char opcode = (unsigned char)instr.opcode;
        fwrite(&opcode, sizeof(unsigned char), 1, file); // write opcode
        unsigned char result = (unsigned char)instr.result.type;
        unsigned result_val = (unsigned)instr.result.val;
        fwrite(&result, sizeof(unsigned char), 1, file); // write result type
        fwrite(&result_val, sizeof(unsigned), 1, file); // write result value
        unsigned char arg1 = (unsigned char)instr.arg1.type;
        unsigned arg1_val = (unsigned)instr.arg1.val;
        fwrite(&arg1, sizeof(unsigned char), 1, file); // write arg1 type
        fwrite(&arg1_val, sizeof(unsigned), 1, file); // write arg1 value
        unsigned char arg2 = (unsigned char)instr.arg2.type;
        unsigned arg2_val = (unsigned)instr.arg2.val;
        fwrite(&arg2, sizeof(unsigned char), 1, file); // write arg2 type
        fwrite(&arg2_val, sizeof(unsigned), 1, file); // write arg2 value
    }

    fclose(file);
}

char* get_opcode_name(vmopcode opcode) {
    switch (opcode) {
        case add_v: return "add_v";
        case sub_v: return "sub_v";
        case mul_v: return "mul_v";
        case div_v: return "div_v";
        case mod_v: return "mod_v";
        case newtable_v: return "newtable_v";
        case tablegetelem_v: return "tablegetelem_v";
        case tablesetelem_v: return "tablesetelem_v";
        case assign_v: return "assign_v";
        case nop_v: return "nop_v";
        case jump_v: return "jump_v";
        case jeq_v: return "jeq_v";
        case jne_v: return "jne_v";
        case jgt_v: return "jgt_v";
        case jge_v: return "jge_v";
        case jlt_v: return "jlt_v";
        case jle_v: return "jle_v";
        case pusharg_v: return "pusharg_v";
        case call_v: return "call_v";
        case funcenter_v: return "funcenter_v";
        case funcexit_v: return "funcexit_v";
        default: return "unknown";
    }
}

char* get_type_name(vmarg_t type) {
    switch (type) {
        case global_a: return "global_a";
        case local_a: return "local_a";
        case formal_a: return "formal_a";
        case bool_a: return "bool_a";
        case string_a: return "string_a";
        case number_a: return "number_a";
        case nil_a: return "nil_a";
        case userfunc_a: return "userfunc_a";
        case libfunc_a: return "libfunc_a";
        case retval_a: return "retval_a";
        default: return "unknown";
    }
}

void write_text_file(const char* filename) {
    FILE* file = fopen(filename, "w");
    if (file == NULL) {
        return;
    }

    // magic number
    fprintf(file, "340200501\n\n");
    // string table
    for (unsigned i = 0; i < _stringConstTableSize; i++) {
        fprintf(file, "[%02u]\t%s\n", i, _stringConstTable[i]);
    }
    fprintf(file, "\n");
    // number table
    for (unsigned i = 0; i < _numConstTableSize; i++) {
        fprintf(file, "[%02u]\t%f\n", i, _numConstTable[i]);
    }
    fprintf(file, "\n");
    // user function table
    for (unsigned i = 0; i < _userFuncTableSize; i++) {
        fprintf(file, "[%02u]\tid=%s\taddress=%u\tlocalsSize=%u\n", i, _userFuncTable[i].name, _userFuncTable[i].taddress, _userFuncTable[i].locals);
    }
    fprintf(file, "\n");
    // lib function table
    for (unsigned i = 0; i < _namedLibfuncTableSize; i++) {
        fprintf(file, "[%02u]\t%s\n", i, _namedLibfuncTable[i]);
    }
    fprintf(file, "\n");
    // code
    extern instruction* tcode_instructions;
    extern size_t tcode_instruction_count;
    for (size_t i = 0; i < tcode_instruction_count; i++) {
        instruction instr = tcode_instructions[i];
        char result_str[40], arg1_str[40], arg2_str[40];
        sprintf(result_str, "%s (%u)", get_type_name(instr.result.type), instr.result.val);
        sprintf(arg1_str, "%s (%u)", get_type_name(instr.arg1.type), instr.arg1.val);
        sprintf(arg2_str, "%s (%u)", get_type_name(instr.arg2.type), instr.arg2.val);
        fprintf(file, "%-5zu %-15s %-20s %-20s %-20s (line %u)\n", i, get_opcode_name(instr.opcode), result_str, arg1_str, arg2_str, instr.srcLine);
    }

    fclose(file);
}
