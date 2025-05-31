#include <stdlib.h>
#include <stdint.h>
#include <stdio.h>
#include "definitions.h"

void decodeBranch(state_t *state) {
  uint32_t instruction = state->instruction;
  switch ((instruction & 0xE0000000) >> 29) {
    case 6:
      state->decode_info->xn = (instruction >> 5) & 0x1F;
      state->decode_info->is_Reg = 1;
      state->decode_info->is_Cond = 0;
      break;
    case 2: {
      int32_t simm19 = (int32_t)(instruction << 8) >> 13;
      state->decode_info->offset = (int64_t)simm19 * 4;
      state->decode_info->cond = instruction & 0xF;
      state->decode_info->is_Cond = 1;
      state->decode_info->is_Reg = 0;
      break;
    }
    case 0: {
      int32_t simm26 = (int32_t)(instruction << 6) >> 6;
      state->decode_info->offset = (int64_t)simm26 * 4;
      state->decode_info->is_Cond = 0;
      state->decode_info->is_Reg = 0;
      break;
    }
    default:
      fprintf(stderr, "Unknown branch instruction");
      state->terminated = 1;
      break;
  }
}

void decodeDPIReg(state_t *state) {
  decoded_t *info = state->decode_info;
  uint32_t instruction = state->instruction;

  info->rd  = instruction & 0x1F;
  info->rn  = (instruction >> 5) & 0x1F;
  info->operand = (instruction >> 10) & 0x3F;
  info->rm  = (instruction >> 16) & 0x1F;
  info->opr = (instruction >> 21) & 0xF;
  info->M   = (instruction >> 28) & 0x1;
  info->opc = (instruction >> 29) & 0x3;
  info->sf  = (instruction >> 31) & 0x1;

  info->is_Arith = 0;
  info->is_BL = 0;
  info->is_Mul = 0;

  if (info->M == 0) {
    if ((info->opr & 0x9) == 0x8) {
      info->is_Arith = 1;
    } else if ((info->opr & 0x8) == 0x0) {
      info->is_BL = 1;
    }
  } else if ((info->M == 1) && (info->opr == 0x8)) {
    info->is_Mul = 1;
    info->ra = info->operand & 0x1F;
    // int x = (info->operand >> 5) & 0x1;
  } else {
    fprintf(stderr, "Undefined Instruction\n");
  }

  // uint8_t shift = (instruction >> 22) & 0x3;
  // uint8_t N_bit = (instruction >> 21) & 0x1;

  // Can add more fields to support
  // the shift type at decode rather than at execute
  //info->shift_type = shift;
  //info->N = N;
}

void decodeGroup(state_t *state) {
  uint32_t instruction = state->instruction;

  // check if instruction is halt
  if (instruction == HALT_INSTR) {
    state->terminated = 1;
    state->instr_type = HALT;
    state->registers[PC] -= 4;
  } else if (((instruction >> 26) & 0x7) == 0x5) {
    state->instr_type = BRANCH;
  } else if (((instruction >> 25) & 0x5) == 0x4) {
    state->instr_type = SDT;
  } else if (((instruction >> 25) & 0x7) == 0x5) {
    state->instr_type = DPI_REG;
  } else if (((instruction >> 26) & 0x7) == 0x4) {
    state->instr_type = DPI_IMM;
  }
}

void decodeSDT(state_t *state) {
  uint32_t instr = state->instruction;
  decoded_t *dec_inf = state->decode_info;
  dec_inf->sf = (instr >> 30) & FIRST_BIT;
  dec_inf->U = (instr >> 24) & FIRST_BIT;
  dec_inf->L = (instr >> 22) & FIRST_BIT;
  dec_inf->operand = (instr >> 10) & FIRST_12_BITS;
  dec_inf->xn = (instr >> 5) & FIRST_5_BITS;
  dec_inf->rt = instr & FIRST_5_BITS;
  // Otherwise, nothing happens, go to next decode function
}

void decodeDPIImm(state_t *state) {
  const uint32_t instruction = state->instruction;
  decoded_t *dec_inf = state->decode_info;
  // further decoding if the instruction type is DPI_IMM
  if (state->instr_type == DPI_IMM) {
    dec_inf->rd = instruction & FIRST_5_BITS;
    dec_inf->opi = (instruction >> 23) & FIRST_3_BITS;
    dec_inf->opc = (instruction >> 29) & FIRST_2_BITS;
    dec_inf->sf = (instruction >> 31) & FIRST_BIT;

    const uint8_t opi = dec_inf->opi;
    // if opi is 0b010 (2) then this is arithmetic
    // if opi is 0b101 (5) then this is wide move
    if (opi == 2) {
      dec_inf->is_Arith = 1;
      dec_inf->is_WMove = 0;
    } else if (opi == 5) {
      dec_inf->is_WMove = 1;
      dec_inf->is_Arith = 0;
    } else {
      fprintf(stderr, "unknown instruction");
    }

    if (dec_inf->is_Arith) {
      dec_inf->rn = (instruction >> 5) & FIRST_5_BITS;
      dec_inf->operand = (instruction >> 10) & FIRST_12_BITS;
      dec_inf->sh = (instruction >> 22) & FIRST_BIT;
    } else {
      // so this must be a wide move
      // we know operand is imm16 << (hw * 16) so rather than storing hw value
      // in state we will just do this calculation now
      const uint32_t operand = (instruction >> 5) & FIRST_16_BITS;
      const uint32_t hw = (instruction >> 21) & FIRST_2_BITS;
      // in 32 bit mode hw can only be 0 or 1
      if (!dec_inf->sf && hw > 1) {
        fprintf(stderr, "unknown instruciton");
      }
      dec_inf->operand = operand;
      dec_inf->hw = hw;
    }
  }
}