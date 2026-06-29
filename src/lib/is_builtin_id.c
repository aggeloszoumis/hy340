#include "../include/alpha.h"
#include <string.h>

const char *alpha_library_builtins[ALPHA_LIBRARY_BUILTINS_COUNT] = {
    "print",
    "input",
    "objectmemberkeys",
    "objecttotalmembers",
    "objectcopy",
    "totalarguments",
    "argument",
    "typeof",
    "strtonum",
    "sqrt",
    "cos",
    "sin",
};

int is_builtin_id(const char *id) {
    for (size_t i = 0; i < ALPHA_LIBRARY_BUILTINS_COUNT; i++) {
        if (strcmp(id, alpha_library_builtins[i]) == 0) {
            return 1;
        }
    }
    return 0;
}
