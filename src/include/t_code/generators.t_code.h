#ifndef TCODE_GENERATORS_H
#define TCODE_GENERATORS_H
#include "../quad.h"
#include "defs.t_code.h"

/*
 * tcode_generators.h
 * HY340 - Phase 4: target (t-code) generation.
 *
 * One generate_X per i-code opcode. Each translates a single quad into one or
 * more AVM instructions (most are 1:1; FUNCSTART/RETURN emit several).
 *
 * REQUIRES the i-code `quad` type from your phase-3 headers. Include it BEFORE
 * this file, e.g.:
 *     #include "quads.h"     // or whatever you named it
 *
 */

/* Signature shared by every generator and by the dispatch table. */
typedef void (*generator_func_t)(quad*);

/* ---- arithmetic (lecture 14, slide 18) ---- */
void generate_ADD          (quad* q);
void generate_SUB          (quad* q);
void generate_MUL          (quad* q);
void generate_DIV          (quad* q);
void generate_MOD          (quad* q);
void generate_UMINUS       (quad* q);   /* lowered to: mul by numeric const -1 */

/* ---- assignment / tables / nop (slide 19) ---- */
void generate_ASSIGN       (quad* q);
void generate_NEWTABLE     (quad* q);   /* i-code opcode is tablecreate */
void generate_TABLEGETELEM (quad* q);
void generate_TABLESETELEM (quad* q);   /* mind your arg/result order */
void generate_NOP          (quad* q);

/* ---- logical (slides 21-23); leave as empty stubs if you short-circuited in phase 3 ---- */
void generate_AND          (quad* q);
void generate_OR           (quad* q);
void generate_NOT          (quad* q);

/* ---- jumps & relationals (slides 14-20); each sets result = target instr. no. ---- */
void generate_JUMP         (quad* q);
void generate_IF_EQ        (quad* q);
void generate_IF_NOTEQ     (quad* q);
void generate_IF_LESSEQ    (quad* q);
void generate_IF_GREATEREQ (quad* q);
void generate_IF_LESS      (quad* q);
void generate_IF_GREATER   (quad* q);

/* ---- function calls (slide 24) ---- */
void generate_CALL         (quad* q);
void generate_PARAM        (quad* q);
void generate_GETRETVAL    (quad* q);

/* ---- function definition / return (slides 25-27) ---- */
void generate_FUNCSTART    (quad* q);   /* emits a skip-jump + funcenter */
void generate_RETURN       (quad* q);   /* i-code opcode is ret: assign retval + jump to funcend */
void generate_FUNCEND      (quad* q);

/*
 * Internal helpers (NOT in the dispatch table):
 *   generate()            - generic 1:1 emitter for the trivial opcodes (slide 18)
 * Pass your own vmopcode enum value as `op`.
 */
void tgenerate            (quad* icode_quad);

/*
 * Dispatch table indexed by iopcode. DEFINE it in your .c file in the SAME
 * order as your iopcode enum, so generators[quad->op] resolves correctly.
 *
 * Driver: walk the quad array, call generators[quad->op] for each, then
 * patch_incomplete_jumps() at the end.
 *
 * dont forget to assign taddress to each quad before emission!
 */
extern generator_func_t generators[];
void generate_target_code(void);

#endif /* TCODE_GENERATORS_H */
