#include "../include/symtable.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../include/quad.h"
#include "../include/alpha.h"

// allocates the hash table and marks all buckets as empty
SymbolTableEntry* alpha_sym_initialize() {
  SymbolTableEntry* alpha_symTable =
      (SymbolTableEntry*)calloc(NUM_BUCKETS, sizeof(SymbolTableEntry));

  for (int i = 0; i < NUM_BUCKETS; i++) {
    alpha_symTable[i].isActive = false;
    alpha_symTable[i].next = NULL;
  }
  for (int i = 0; i < ALPHA_LIBRARY_BUILTINS_COUNT; i++) {
    alpha_sym_insert(alpha_symTable, alpha_library_builtins[i], 0, 0, LIBFUNC);
  }
  return alpha_symTable;
}

// hash function for hash table indexing - sym table is a hash map
unsigned int hash(const char* name) {
  unsigned int hash_value = 0;

  for (const char* ptr = name; *ptr != '\0'; ptr++) {
    hash_value += (unsigned int)(*ptr);
  }
  return hash_value % NUM_BUCKETS;
}

// walks the entire table to find the deepest scope level currently stored
unsigned int find_max_scope(SymbolTableEntry* symTable) {
  SymbolTableEntry* current;
  unsigned int current_scope;
  unsigned int max_scope = 0;

  for (int i = 0; i < NUM_BUCKETS; i++) {
    current = &symTable[i];
    while (current != NULL) {
      current_scope = 0;
      // scope lives in different union members depending on symbol type
      if (current->type == USERFUNC || current->type == LIBFUNC) {
        if (current->value.funcVal != NULL) {
          current_scope = current->value.funcVal->scope;
        }
      } else {
        if (current->value.varVal != NULL) {
          current_scope = current->value.varVal->scope;
        }
      }
      if (current_scope > max_scope) {
        max_scope = current_scope;
      }
      current = current->next;
    }
  }
  return max_scope;
}

// inserts a symbol into the table. returns false if a symbol with
// the same name already exists at the same scope (duplicate declaration)
bool alpha_sym_insert(SymbolTableEntry* symTable, const char* name,
                      unsigned int scope, unsigned int line,
                      enum SymbolType type) {
  SymbolTableEntry* new_entry;
  SymbolTableEntry* current;

  // walk the chain to check for duplicates
  current = &symTable[hash(name)];
  while (current != NULL) {
    if (current->isActive) {
      if (current->type == USERFUNC || current->type == LIBFUNC) {
        if (current->value.funcVal != NULL &&
            strcmp(current->value.funcVal->name, name) == 0 &&
            (current->value.funcVal->scope == scope)) {
          return false;
        }
      } else {
        if (current->value.varVal != NULL &&
            strcmp(current->value.varVal->name, name) == 0 &&
            (current->value.varVal->scope == scope)) {
          return false;
        }
      }
    }
    if (current->next == NULL) {
      break;
    }
    current = current->next;
  }

  // if the bucket's head node is unused (null payload), claim it directly
  // instead of allocating a new node — avoids an extra malloc for the
  // first entry in each bucket
  if (type == USERFUNC || type == LIBFUNC) {
    if (current->value.funcVal == NULL) {
      current->isActive = true;
      current->type = type;
      current->value.funcVal = (Function*)malloc(sizeof(Function));
      current->value.funcVal->name = strdup(name);
      current->value.funcVal->scope = scope;
      current->value.funcVal->line = line;
      current->value.funcVal->locals = 0;
      current->value.funcVal->iaddress = 0;
      current->value.funcVal->taddress = 0;
    } else {
      // head is occupied — chain a new node after current
      new_entry = (SymbolTableEntry*)malloc(sizeof(SymbolTableEntry));
      new_entry->next = current->next;
      current->next = new_entry;
      new_entry->isActive = true;
      new_entry->type = type;
      new_entry->value.funcVal = (Function*)malloc(sizeof(Function));
      new_entry->value.funcVal->name = strdup(name);
      new_entry->value.funcVal->scope = scope;
      new_entry->value.funcVal->line = line;
      new_entry->value.funcVal->locals = 0;
      new_entry->value.funcVal->iaddress = 0;
      new_entry->value.funcVal->taddress = 0;
    }
  } else {
    if (current->value.varVal == NULL) {
      current->isActive = true;
      current->type = type;
      current->value.varVal = (Variable*)malloc(sizeof(Variable));
      current->value.varVal->name = strdup(name);
      current->value.varVal->scope = scope;
      current->value.varVal->line = line;
      current->value.varVal->offset = getOffset();
      current->value.varVal->space = getScopeSpace();
    } else {
      new_entry = (SymbolTableEntry*)malloc(sizeof(SymbolTableEntry));
      new_entry->next = current->next;
      current->next = new_entry;
      new_entry->isActive = true;
      new_entry->type = type;
      new_entry->value.varVal = (Variable*)malloc(sizeof(Variable));
      new_entry->value.varVal->name = strdup(name);
      new_entry->value.varVal->scope = scope;
      new_entry->value.varVal->line = line;
      new_entry->value.varVal->offset = getOffset();
      new_entry->value.varVal->space = getScopeSpace();
    }
  }
  return true;
}

// looks up a symbol by name AND scope — returns null if not found or hidden
SymbolTableEntry* alpha_sym_lookup(SymbolTableEntry* symTable, const char* name,
                                   unsigned int scope) {
  SymbolTableEntry* current;

  for (unsigned int s = scope; s != (unsigned int)-1; s--) {
    current = &symTable[hash(name)];
    while (current != NULL) {
      if (current->isActive) {
        if ((current->type == USERFUNC || current->type == LIBFUNC) &&
            current->value.funcVal != NULL) {
          if (strcmp(current->value.funcVal->name, name) == 0 &&
              current->value.funcVal->scope == s) {
            return current;
          }
        } else if (current->value.varVal != NULL) {
          if (strcmp(current->value.varVal->name, name) == 0 &&
              current->value.varVal->scope == s) {
            return current;
          }
        }
      }
      current = current->next;
    }
  }
  return NULL;
}

// deactivates all symbols at the given scope — used when leaving a scope block.
// entries stay in the table (not freed) so re-lookup still works if needed,
// but they won't match in normal lookups since isActive is checked there.
void alpha_sym_hide(SymbolTableEntry* symTable, unsigned int scope) {
  SymbolTableEntry* current;

  for (int i = 0; i < NUM_BUCKETS; i++) {
    current = &symTable[i];
    while (current != NULL) {
      if (current->isActive) {
        if (current->type == USERFUNC || current->type == LIBFUNC) {
          if (current->value.funcVal != NULL &&
              current->value.funcVal->scope == scope) {
            current->isActive = false;
          }
        } else if (current->value.varVal != NULL) {
          if (current->value.varVal->scope == scope) {
            current->isActive = false;
          }
        }
      }
      current = current->next;
    }
  }
}

// prints all symbols grouped by scope (skips scope 0 — globals are implicit)
void alpha_sym_print(SymbolTableEntry* symTable) {
  SymbolTableEntry* current;
  unsigned int max_scope;

  max_scope = find_max_scope(symTable);

  for (unsigned int scope = 0; scope <= max_scope; scope++) {
    printf("\n");
    printf("----------      Scope #%u      ----------\n", scope);
    // for each scope, scan every bucket — not ideal but fine for debug output
    for (int i = 0; i < NUM_BUCKETS; i++) {
      current = &symTable[i];
      while (current != NULL) {
        if (current->type == USERFUNC || current->type == LIBFUNC) {
          if (current->value.funcVal != NULL &&
              current->value.funcVal->scope == scope) {
            printf("\"%s\" ", current->value.funcVal->name);
            if (current->type == USERFUNC) {
              printf("[user function] ");
            } else {
              printf("[library function] ");
            }
            printf("(line %u) (scope %u)\n", current->value.funcVal->line,
                   current->value.funcVal->scope);
          }
        } else {
          if (current->value.varVal != NULL &&
              current->value.varVal->scope == scope) {
            printf("\"%s\" ", current->value.varVal->name);
            if (current->type == GLOBAL_VAR) {
              printf("[global variable] ");
            } else if (current->type == LOCAL_VAR) {
              printf("[local variable] ");
            } else {
              printf("[formal argument] ");
            }
            printf("(line %u) (scope %u)\n", current->value.varVal->line,
                   current->value.varVal->scope);
          }
        }
        current = current->next;
      }
    }
  }
}
