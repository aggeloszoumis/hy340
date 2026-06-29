#include "../../include/t_code/instructionlib.t_code.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

instruction* tcode_instructions = NULL;
size_t tcode_instruction_count = 0;

static size_t tcode_instruction_total = 0;

incomplete_jump* incomplete_jumps = NULL;

/**
 * @usage: Expand the internal t-code instruction array by
 * __TCODE_INSTRUCTION_EXPAND_SIZE entries. Called automatically by
 * tcode_emit() when the array is full. Aborts on allocation failure.
 */
static void tcode_expand(void) {
  assert(tcode_instruction_count == tcode_instruction_total);
  instruction* p = (instruction*)realloc(
      tcode_instructions,
      (tcode_instruction_total + __TCODE_INSTRUCTION_EXPAND_SIZE) *
          sizeof(instruction));
  if (p != NULL) {
    tcode_instructions = p;
    tcode_instruction_total += __TCODE_INSTRUCTION_EXPAND_SIZE;
  } else {
    fprintf(stderr,
            "Error: could not allocate memory for t-code instructions.\n");
    exit(EXIT_FAILURE);
  }
}

/**
 * @usage: Append a new instruction to the t-code instruction array.
 *          Pass zero-initialised vmargs for unused operands.
 *          The array auto-expands when full.
 */
void tcode_emit(vmopcode opcode, vmarg arg1, vmarg arg2, vmarg result,
                unsigned srcLine) {
  if (tcode_instruction_count == tcode_instruction_total) {
    tcode_expand();
  }
  instruction* i = &tcode_instructions[tcode_instruction_count++];
  i->opcode = opcode;
  i->result = result;
  i->arg1 = arg1;
  i->arg2 = arg2;
  i->srcLine = srcLine;
}

void tcode_add_incomplete_jump(unsigned tinstrNo, unsigned iaddress) {
  incomplete_jump* p = (incomplete_jump*)malloc(sizeof(incomplete_jump));
  if (p == NULL) {
      fprintf(stderr, "Error: could not allocate memory for incomplete jump.\n");
      exit(EXIT_FAILURE);
  }
  p->tinstrNo = tinstrNo;
  p->iaddress = iaddress;
  p->next = incomplete_jumps;
  incomplete_jumps = p;
}

size_t tcode_next_instruction_label(void) { return tcode_instruction_count; }
