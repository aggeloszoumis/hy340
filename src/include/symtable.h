#ifndef SYMTABLE
#define SYMTABLE

#include <stdbool.h>

#define NUM_BUCKETS 32

enum SymbolType {
    GLOBAL_VAR,
    LOCAL_VAR,
    FORMAL_ARG,
    USERFUNC,
    LIBFUNC
};

typedef enum scopeSpace {
    programVar,
    functionLocal,
    formalArg
} scopeSpace;

typedef struct Variable {
    char *name;
    unsigned int scope;
    unsigned int line;
    unsigned int offset; // order within scope space
    scopeSpace space; // variable category for offset calculation
} Variable;

typedef struct Function {
    const char *name;
    unsigned int scope;
    unsigned int line;
    unsigned int locals; // num of local variables
    unsigned int iaddress; // funcstart quad
    unsigned int taddress; // funcstart address in target code
} Function;

typedef struct SymbolTableEntry {
    bool isActive;
    union {
        Variable *varVal;
        Function *funcVal;
    } value;
    enum SymbolType type;
    struct SymbolTableEntry *next;
} SymbolTableEntry;

SymbolTableEntry *alpha_sym_initialize();

bool alpha_sym_insert(SymbolTableEntry *symTable, const char *name, unsigned int scope, unsigned int line, enum SymbolType type);

SymbolTableEntry *alpha_sym_lookup(SymbolTableEntry *symTable, const char *name, unsigned int scope);

void alpha_sym_hide(SymbolTableEntry *symTable, unsigned int scope);

void alpha_sym_print(SymbolTableEntry *symTable);

int alpha_sym_hash(const char *id);

#endif