#ifndef TCODE_FUNCTION_STACK_H
#define TCODE_FUNCTION_STACK_H

#include <stdio.h>
#include <stddef.h>

/**
 * @usage: the function stack tracks information about currently processing icode -> tcode
 * function definitions. it is currently used for:
 *
 * 1. since funcdefs are all over the place in icode, unintentional calls because of code flow
 * and intentional return statements are not skipping to the end of the function body.
 * thus, we track a backpatch list of instructions to patch to the skip jump point (funcend/exit)
 */

typedef struct function_stack_entry_t {
    /**
     * List of t-code instruction labels corresponding to jumps that need to be backpatched
     * to the function's skip-jump point
     */
    size_t * skip_jump_list;
    size_t skip_jump_list_size;
} tcode_function_stack_entry;

extern tcode_function_stack_entry * tcode_function_stack;
extern size_t tcode_function_stack_size;

void tcode_function_stack_push(void);
void tcode_function_stack_pop(void);
// adds the tinstr to the skip jump list of the current function stack entry top
void tcode_function_stack_add_skip_jump(size_t tinstrNo);
tcode_function_stack_entry t_code_function_stack_peek(void);
void tcode_function_stack_patch_skip_jumps(size_t targetLabel);


#endif // TCODE_FUNCTION_STACK_H
