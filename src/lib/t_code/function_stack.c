#include "../../include/t_code/function_stack.t_code.h"
#include "../../include/t_code/defs.t_code.h"
#include "../../include/t_code/instructionlib.t_code.h"

#include <stdlib.h>
#include <stdio.h>

tcode_function_stack_entry * tcode_function_stack = NULL;
size_t tcode_function_stack_size = 0;

static size_t tcode_function_stack_capacity = 0;

#define TCODE_FUNCTION_STACK_EXPAND_SIZE 16

/**
 * @usage: Push a new function stack entry for the function currently being
 *          translated. Allocates a fresh skip-jump list.
 */
void tcode_function_stack_push(void) {
    if (tcode_function_stack_size == tcode_function_stack_capacity) {
        tcode_function_stack_capacity += TCODE_FUNCTION_STACK_EXPAND_SIZE;
        tcode_function_stack_entry * new_stack = (tcode_function_stack_entry *)realloc(
            tcode_function_stack,
            tcode_function_stack_capacity * sizeof(tcode_function_stack_entry));
        if (!new_stack) {
            fprintf(stderr, "Error: could not allocate memory for function stack.\n");
            exit(EXIT_FAILURE);
        }
        tcode_function_stack = new_stack;
    }

    tcode_function_stack_entry * entry = &tcode_function_stack[tcode_function_stack_size++];
    entry->skip_jump_list = NULL;
    entry->skip_jump_list_size = 0;
}

/**
 * @usage: Pop the top function stack entry and free its skip-jump list.
 */
void tcode_function_stack_pop(void) {
    if (tcode_function_stack_size == 0) {
        fprintf(stderr, "Error: attempted to pop from empty function stack.\n");
        exit(EXIT_FAILURE);
    }

    tcode_function_stack_entry * entry = &tcode_function_stack[--tcode_function_stack_size];
    free(entry->skip_jump_list);
    entry->skip_jump_list = NULL;
    entry->skip_jump_list_size = 0;
}

/**
 * @usage: Append a t-code instruction number to the current function's
 *          skip-jump list. These instructions will later be patched to
 *          jump over the function body (to funcend/exit).
 */
void tcode_function_stack_add_skip_jump(size_t tinstrNo) {
    if (tcode_function_stack_size == 0) {
        fprintf(stderr, "Error: attempted to add skip jump to empty function stack.\n");
        exit(EXIT_FAILURE);
    }

    tcode_function_stack_entry * entry = &tcode_function_stack[tcode_function_stack_size - 1];
    size_t * new_list = (size_t *)realloc(
        entry->skip_jump_list,
        (entry->skip_jump_list_size + 1) * sizeof(size_t));
    if (!new_list) {
        fprintf(stderr, "Error: could not expand skip jump list.\n");
        exit(EXIT_FAILURE);
    }

    entry->skip_jump_list = new_list;
    entry->skip_jump_list[entry->skip_jump_list_size++] = tinstrNo;
}

/**
 * @usage: Return the current top of the function stack by value.
 */
tcode_function_stack_entry t_code_function_stack_peek(void) {
    if (tcode_function_stack_size == 0) {
        fprintf(stderr, "Error: attempted to peek empty function stack.\n");
        exit(EXIT_FAILURE);
    }
    return tcode_function_stack[tcode_function_stack_size - 1];
}

/**
 * @usage: Patch every instruction recorded in the current function's
 *          skip-jump list so that it jumps to targetLabel.
 */
void tcode_function_stack_patch_skip_jumps(size_t targetLabel) {
    if (tcode_function_stack_size == 0) {
        fprintf(stderr, "Error: attempted to patch skip jumps on empty function stack.\n");
        exit(EXIT_FAILURE);
    }

    tcode_function_stack_entry * entry = &tcode_function_stack[tcode_function_stack_size - 1];
    for (size_t i = 0; i < entry->skip_jump_list_size; i++) {
        size_t instrNo = entry->skip_jump_list[i];
        tcode_instructions[instrNo].result.val = targetLabel;
    }
}
