#ifndef TCODE_INSTRUCTIONLIB_H
#define TCODE_INSTRUCTIONLIB_H

#include "defs.t_code.h"

extern instruction* tcode_instructions;
extern size_t tcode_instruction_count;

// emissions
void tcode_emit(vmopcode opcode, vmarg arg1, vmarg arg2, vmarg result, unsigned srcLine);
void tcode_add_incomplete_jump(unsigned tinstrNo, unsigned iaddress);

// metadata
size_t tcode_next_instruction_label();

#endif
