
#ifndef ENCODE_FUNCS_H
#define ENCODE_FUNCS_H
#include "definitions.h"

uint32_t encode_DPArith(instruction_t *instr);
uint32_t encode_DPLogical(instruction_t *instr);
uint32_t encode_SDT(instruction_t *instr);
uint32_t encode_Branch(instruction_t *instr);
uint32_t encode_Mul(instruction_t *instr);
uint32_t encode_WM(instruction_t *instr);
uint32_t encode(instruction_t *instr);

#endif //ENCODE_FUNCS_H
