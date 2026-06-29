#include "../../include/t_code/generators.t_code.h"
#include "../../include/t_code/defs.t_code.h"
#include "../../include/t_code/instructionlib.t_code.h"
#include "../../include/quad.h"
#include "../../include/t_code/function_stack.t_code.h"

/* ---- arithmetic ---- */

void generate_ADD(quad* q)
{
    vmarg arg1, arg2, result;
    make_operand(q->arg1, &arg1);
    make_operand(q->arg2, &arg2);
    make_operand(q->result, &result);

    tcode_emit(add_v, arg1, arg2, result, q->line);
}

void generate_SUB(quad* q)
{
    vmarg arg1, arg2, result;
    make_operand(q->arg1, &arg1);
    make_operand(q->arg2, &arg2);
    make_operand(q->result, &result);

    tcode_emit(sub_v, arg1, arg2, result, q->line);
}

void generate_MUL(quad* q)
{
    vmarg arg1, arg2, result;
    make_operand(q->arg1, &arg1);
    make_operand(q->arg2, &arg2);
    make_operand(q->result, &result);

    tcode_emit(mul_v, arg1, arg2, result, q->line);
}

void generate_DIV(quad* q)
{
    vmarg arg1, arg2, result;
    make_operand(q->arg1, &arg1);
    make_operand(q->arg2, &arg2);
    make_operand(q->result, &result);

    tcode_emit(div_v, arg1, arg2, result, q->line);
}

void generate_MOD(quad* q)
{
    vmarg arg1, arg2, result;
    make_operand(q->arg1, &arg1);
    make_operand(q->arg2, &arg2);
    make_operand(q->result, &result);

    tcode_emit(mod_v, arg1, arg2, result, q->line);
}

void generate_UMINUS(quad* q)
{
    vmarg arg1, result;
    make_operand(q->arg1, &arg1);
    make_operand(q->result, &result);

    vmarg minus_one = { .type = number_a, .val = consts_newnumber(-1) };
    tcode_emit(mul_v, arg1, minus_one, result, q->line);
}

/* ---- assignment / tables / nop ---- */

void generate_ASSIGN(quad* q)
{
    vmarg arg1, result;
    make_operand(q->arg1, &arg1);
    make_operand(q->result, &result);

    tcode_emit(assign_v, arg1, (vmarg){0}, result, q->line);
}

void generate_NEWTABLE(quad* q)
{
    vmarg result;
    make_operand(q->result, &result);

    tcode_emit(newtable_v, (vmarg){0}, (vmarg){0}, result, q->line);
}

void generate_TABLEGETELEM(quad* q)
{
    vmarg arg1, arg2, result;
    make_operand(q->arg1, &arg1);
    make_operand(q->arg2, &arg2);
    make_operand(q->result, &result);

    tcode_emit(tablegetelem_v, arg1, arg2, result, q->line);
}

void generate_TABLESETELEM(quad* q)
{
    vmarg arg1, arg2, result;
    make_operand(q->arg1, &arg1);
    make_operand(q->arg2, &arg2);
    make_operand(q->result, &result);

    tcode_emit(tablesetelem_v, arg1, arg2, result, q->line);
}

void generate_NOP(quad* q)
{
    tcode_emit(nop_v, (vmarg){0}, (vmarg){0}, (vmarg){0}, q->line);
}

/* ---- logical ---- */

// short circuiting is done in phase 3 - nothing to do here
// we would have to emit the short circuting logic here
void generate_AND(quad* q)
{
    (void)q; // avoid warning
    return;
}

// like AND....
void generate_OR(quad* q)
{
    (void)q; // avoid warning
    return;
}

// NOT gate is implemented by exchanging true and false lists,
// something done in p3. nothing to do here either
void generate_NOT(quad* q)
{
    (void)q; // avoid warning
    return;
}

/* ---- jumps & relationals ---- */

void generate_JUMP(quad* q)
{
    vmarg result = { .type = nil_a, .val = 0 };

    tcode_add_incomplete_jump(tcode_next_instruction_label(), q->label);

    tcode_emit(jump_v, (vmarg){0}, (vmarg){0}, result, q->line);
}

void generate_IF_EQ(quad* q)
{
    vmarg arg1, arg2, result;
    make_operand(q->arg1, &arg1);
    make_operand(q->arg2, &arg2);
    make_operand(q->result, &result);

    tcode_add_incomplete_jump(tcode_next_instruction_label(), q->label);

    tcode_emit(jeq_v, arg1, arg2, result, q->line);
}

void generate_IF_NOTEQ(quad* q)
{
    vmarg arg1, arg2, result;
    make_operand(q->arg1, &arg1);
    make_operand(q->arg2, &arg2);
    make_operand(q->result, &result);

    tcode_add_incomplete_jump(tcode_next_instruction_label(), q->label);

    tcode_emit(jne_v, arg1, arg2, result, q->line);
}

void generate_IF_LESSEQ(quad* q)
{
    vmarg arg1, arg2, result;
    make_operand(q->arg1, &arg1);
    make_operand(q->arg2, &arg2);
    make_operand(q->result, &result);

    tcode_add_incomplete_jump(tcode_next_instruction_label(), q->label);

    tcode_emit(jle_v, arg1, arg2, result, q->line);
}

void generate_IF_GREATEREQ(quad* q)
{
    vmarg arg1, arg2, result;
    make_operand(q->arg1, &arg1);
    make_operand(q->arg2, &arg2);
    make_operand(q->result, &result);

    tcode_add_incomplete_jump(tcode_next_instruction_label(), q->label);

    tcode_emit(jge_v, arg1, arg2, result, q->line);
}

void generate_IF_LESS(quad* q)
{
    vmarg arg1, arg2, result;
    make_operand(q->arg1, &arg1);
    make_operand(q->arg2, &arg2);
    make_operand(q->result, &result);

    tcode_add_incomplete_jump(tcode_next_instruction_label(), q->label);

    tcode_emit(jlt_v, arg1, arg2, result, q->line);
}

void generate_IF_GREATER(quad* q)
{
    vmarg arg1, arg2, result;
    make_operand(q->arg1, &arg1);
    make_operand(q->arg2, &arg2);
    make_operand(q->result, &result);

    tcode_add_incomplete_jump(tcode_next_instruction_label(), q->label);

    tcode_emit(jgt_v, arg1, arg2, result, q->line);
}

/* ---- function calls ---- */

void generate_CALL(quad* q)
{
    vmarg arg1;
    make_operand(q->arg1, &arg1);

    tcode_emit(call_v, arg1, (vmarg){0}, (vmarg){0}, q->line);
}

void generate_PARAM(quad* q)
{
    vmarg arg1;
    make_operand(q->arg1, &arg1);

    tcode_emit(pusharg_v, arg1, (vmarg){0}, (vmarg){0}, q->line);
}

void generate_GETRETVAL(quad* q)
{
    vmarg arg1, result;
    make_operand(q->result, &result);

    arg1.type = retval_a;
    arg1.val = 0;

    tcode_emit(assign_v, arg1, (vmarg){0}, result, q->line);
}

/* ---- function definition / return ---- */

void generate_FUNCSTART(quad* q)
{
    SymbolTableEntry* func = q->result->sym;

    tcode_emit(jump_v, (vmarg){0}, (vmarg){0}, (vmarg){0}, q->line); // jump over func body

    tcode_function_stack_push(); // push a new function stack entry to record skip jumps for this function
    tcode_function_stack_add_skip_jump(tcode_instruction_count - 1); // add the jump to the skip jump list

    unsigned func_index = userfuncs_newfunc(func); // insert if not already present
    _userFuncTable[func_index].taddress = tcode_next_instruction_label(); // record the funcstart address

    vmarg result;
    make_operand(q->result, &result);

    tcode_emit(funcenter_v, (vmarg){0}, (vmarg){0}, result, q->line);
}

void generate_RETURN(quad* q)
{
    if (q->arg1) { // return with value
        vmarg arg1, result;
        make_operand(q->arg1, &arg1);
        result.type = retval_a;
        result.val = 0;
        tcode_emit(assign_v, arg1, (vmarg){0}, result, q->line);
    }

    tcode_emit(jump_v, (vmarg){0}, (vmarg){0}, (vmarg){0}, q->line); // jump to funcend
    tcode_function_stack_add_skip_jump(tcode_instruction_count - 1); // add the jump to the current function's skip jump list
}

void generate_FUNCEND(quad* q)
{
    vmarg result;
    make_operand(q->result, &result);

    tcode_function_stack_entry* entry = &tcode_function_stack[tcode_function_stack_size - 1]; // get the current function stack entry
    size_t funcend_label = tcode_next_instruction_label();

    // backpatch skip jumps to the funcend label
    for (size_t i = 1; i < entry->skip_jump_list_size; i++) {
        tcode_instructions[entry->skip_jump_list[i]].result.val = funcend_label;
    }

    tcode_emit(funcexit_v, (vmarg){0}, (vmarg){0}, result, q->line);

    // the initial jump has to skip over the funcend label
    size_t skip_after_funcend = tcode_next_instruction_label();
    tcode_instructions[entry->skip_jump_list[0]].result.val = skip_after_funcend;

    tcode_function_stack_pop();
}

/* ---- internal helpers ---- */

void tgenerate(quad * icode_quad)
{
    generators[icode_quad->op](icode_quad);
}

/* ---- dispatch table ---- */

generator_func_t generators[] = {
    generate_ASSIGN,      /* assign       */
    generate_ADD,         /* add          */
    generate_SUB,         /* sub          */
    generate_MUL,         /* mul          */
    generate_DIV,         /* op_div       */
    generate_MOD,         /* mod          */
    generate_UMINUS,      /* uminus       */
    generate_AND,         /* op_and       */
    generate_OR,          /* op_or        */
    generate_NOT,         /* op_not       */
    generate_IF_EQ,       /* if_eq        */
    generate_IF_NOTEQ,    /* if_noteq     */
    generate_IF_LESSEQ,   /* if_lesseq    */
    generate_IF_GREATEREQ,/* if_greatereq */
    generate_IF_LESS,     /* if_less      */
    generate_IF_GREATER,  /* if_greater   */
    generate_JUMP,        /* jump         */
    generate_CALL,        /* call         */
    generate_PARAM,       /* param        */
    generate_RETURN,      /* ret          */
    generate_GETRETVAL,   /* getretval    */
    generate_FUNCSTART,   /* funcstart    */
    generate_FUNCEND,     /* funcend      */
    generate_NEWTABLE,    /* tablecreate  */
    generate_TABLEGETELEM,/* tablegetelem */
    generate_TABLESETELEM /* tablesetelem */
};

void generate_target_code(void)
{
    // for each quad, generate target code
    for (unsigned i = 0; i < currQuad; i++) {
        quads[i].taddress = tcode_next_instruction_label(); // assign a target code address to each quad
        generators[quads[i].op](&quads[i]); // call the generator for the quad's opcode
    }

    // check for incomplete jumps and backpatch them
    extern incomplete_jump* incomplete_jumps;
    incomplete_jump* curr = incomplete_jumps;
    while (curr != NULL) {
        if (curr->iaddress == currQuad) { // case: jump to the end of the code
            tcode_instructions[curr->tinstrNo].result.val = tcode_next_instruction_label();
        } else { // case: jump to a valid target
            tcode_instructions[curr->tinstrNo].result.val = quads[curr->iaddress].taddress;
        }
        curr = curr->next;
    }
}
