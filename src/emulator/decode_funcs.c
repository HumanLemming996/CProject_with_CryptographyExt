#include <stdlib.h>
#include <stdint.h>
#include <stdio.h>
#include "definitions.h"
#include "utility_funcs.h"

void decodeGroup(state_t *state) {
  uint32_t instruction = state->instruction;

  // check if instruction is halt
  if (instruction == HALT_INSTR) {
    state->terminated = 1;
    state->instr_type = HALT;
    state->registers[PC] -= 4;
  } else if (((instruction >> 26) & FIRST_3_BITS) == 0x5) {
    state->instr_type = BRANCH;
  } else if (((instruction >> 25) & 0x5) == 0x4) {
    state->instr_type = SDT;
  } else if (((instruction >> 25) & FIRST_3_BITS) == 0x5) {
    state->instr_type = DPI_REG;
  } else if (((instruction >> 26) & FIRST_3_BITS) == 0x4) {
    state->instr_type = DPI_IMM;
  }
}
/*
 * The following function analyses the instruction and extracts the relevant information
 * for each type of instruction into a dedicated struct stored within a union in the state
*/
void decodeBranch(state_t *state) {
  uint32_t instruction = state->instruction;
  switch ((instruction & 0xE0000000) >> 29) {
    case 6:
      state->Branch.xn = (instruction >> 5) & FIRST_5_BITS;
      state->Branch.is_Reg = 1;
      state->Branch.is_Cond = 0;
      break;
    case 2: {
      // Shift instruction by 5 before extending to remove condition in bits 0-4
      int64_t simm19 = signExtend(instruction >> 5, 19);
      state->Branch.offset = simm19 * 4;
      state->Branch.cond = instruction & FIRST_4_BITS;
      state->Branch.is_Cond = 1;
      state->Branch.is_Reg = 0;
      break;
    }
    case 0: {
      int64_t simm26 = signExtend(instruction, 26);
      state->Branch.offset = simm26 * 4;
      state->Branch.is_Cond = 0;
      state->Branch.is_Reg = 0;
      break;
    }
    default:
      fprintf(stderr, "Unknown Branch instruction");
      state->terminated = 1;
      break;
  }
}

void decodeDPIReg(state_t *state) {
  DPReg_inf *info = &state->DPReg;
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
  } else {
    fprintf(stderr, "Unknown Data Processing (Register) instruction\n");
  }
}

void decodeSDT(state_t *state) {
  uint32_t instr = state->instruction;
  SDT_inf *dec_inf = &state->SDT;
  dec_inf->sf = (instr >> 30) & FIRST_BIT;
  dec_inf->U = (instr >> 24) & FIRST_BIT;
  dec_inf->L = (instr >> 22) & FIRST_BIT;
  dec_inf->operand = (instr >> 10) & FIRST_12_BITS;
  dec_inf->xn = (instr >> 5) & FIRST_5_BITS;
  dec_inf->rt = instr & FIRST_5_BITS;
}

void decodeDPIImm(state_t *state) {
  const uint32_t instruction = state->instruction;
  DPImm_inf *dec_inf = &state->DPImm;
  // further decoding if the instruction type is DPI_IMM
  dec_inf->rd = instruction & FIRST_5_BITS;
  dec_inf->opi = (instruction >> 23) & FIRST_3_BITS;
  dec_inf->opc = (instruction >> 29) & FIRST_2_BITS;
  dec_inf->sf = (instruction >> 31) & FIRST_BIT;

  switch (dec_inf->opi) {
    case ARITH:
      dec_inf->is_Arith = 1;
      dec_inf->is_WMove = 0;

      dec_inf->rn = (instruction >> 5) & FIRST_5_BITS;
      dec_inf->operand = (instruction >> 10) & FIRST_12_BITS;
      dec_inf->sh = (instruction >> 22) & FIRST_BIT;
      break;

    case WMOVE:
      dec_inf->is_Arith = 0;
      dec_inf->is_WMove = 1;

      const uint32_t operand = (instruction >> 5) & FIRST_16_BITS;
      const uint32_t hw = (instruction >> 21) & FIRST_2_BITS;
      // in 32 bit mode hw can only be 0 or 1
      if (!dec_inf->sf && hw > 1) {
        fprintf(stderr, "Unknown Data Processing (Immediate) instruction\n");
      }
      dec_inf->operand = operand;
      dec_inf->hw = hw;
      break;

    default:
      fprintf(stderr, "Unknown Data Processing (Immediate) instruction\n");
      state->terminated = 1;
      break;
  }
}