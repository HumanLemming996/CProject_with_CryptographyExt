#include <stdlib.h>
#include <stdint.h>
#include <stdio.h>
#include "definitions.h"
#include "execute_funcs.h"
#include "utility_funcs.h"

void executeBranch(state_t *state) {
  if (state->decode_info->is_Reg) {
    uint64_t newPC = state->registers[state->decode_info->xn];
    state->registers[PC] = newPC;
  } else if (state->decode_info->is_Cond) {
    if (checkCond(state)) {
      state->registers[PC] += state->decode_info->offset - 4;
    }
  } else {
    state->registers[PC] += state->decode_info->offset - 4;
  }
}


void executeDPIImmArith(state_t *state, int r_width, const uint64_t mask) {
  const decoded_t *dec_inf = state->decode_info;
  uint64_t rn_value = state->registers[dec_inf->rn];
  uint64_t operand_2 = dec_inf->operand;
  uint64_t res = 0;

  int set_pflags = 0;

  // shifting the operand if needed
  if (dec_inf->sh) {
    operand_2 <<= 12;
  }

  // apply 32 bit mask for 32 bit register execution
  if (r_width == 32) {
    operand_2 &= FIRST_32_BITS;
    rn_value &= FIRST_32_BITS;
  }

  // doing the appropriate operation based on the opc
  switch (dec_inf->opc) {
    case (0):
      res = rn_value + operand_2;
      break;

    case (1):
      res = rn_value + operand_2;
      set_pflags = 1;
      break;

    case (2):
      res = rn_value - operand_2;
      break;

    case (3):
      res = rn_value - operand_2;
      set_pflags = 1;
      break;

    default:
      fprintf(stderr, "Unknown Instruction");
  }
  res &= mask;

  // first set the condition flags if we need to
  if (set_pflags) {
    // first set a temp pstate value to 0 (clear everything)
    uint64_t temp_pstate = 0;

    // checking the MSB of res (sign bit) for Nflag
    temp_pstate =(res >> (r_width - 1) & FIRST_BIT) ? temp_pstate | N : temp_pstate;
    temp_pstate = res == 0 ? temp_pstate | Z : temp_pstate;

    // now to check for unsigned overflow/underflow for Cflag
    if (dec_inf->opc == 1 && (res < rn_value || res < operand_2)) {
      temp_pstate |= C;
    } else if (dec_inf->opc == 3 && (rn_value < operand_2)) {
      temp_pstate |= C;
    }

    // now to check for signed overflow/underflow for Vflag
    // to do this we will cast variables to signed representation
    int64_t signed_rn, signed_res, signed_op2;
    if (r_width == 32) {
      signed_rn = (int32_t) rn_value;
      signed_res = (int32_t) res;
      signed_op2 = (int32_t) operand_2;
    } else {
      signed_rn = (int64_t) rn_value;
      signed_res = (int64_t) res;
      signed_op2 = (int64_t) operand_2;
    }

    if (dec_inf->opc == 1) {
      if (signed_rn > 0 && signed_op2 > 0 && signed_res < 0) {
        temp_pstate |= V;
      } else if (signed_rn < 0 && signed_op2 < 0 && signed_res > 0) {
        temp_pstate |= V;
      }
    } else if (dec_inf->opc == 3) {
      if (signed_rn < 0 && signed_op2 > 0 && signed_res > 0) {
        temp_pstate |= V;
      } else if (signed_rn > 0 && signed_op2 <0 && signed_res < 0) {
        temp_pstate |= V;
      }
    }
    // now we need to set pstate register
    state->registers[PSTATE] = temp_pstate;
  }

  // now we have to write res back to rd - (11111 aka 0x1f is a dontcare
  // unless set_pflags is 1, then we do not write back as this represents ZR
  if (dec_inf->rd < ZR) {
    state->registers[dec_inf->rd] = res;
  }
}

void executeDPIImmWideMove(state_t *state, int r_width, const uint64_t mask) {
  const decoded_t *dec_inf = state->decode_info;
  uint64_t operand = ((uint64_t) dec_inf->operand) << (dec_inf->hw * 16);

  switch (dec_inf->opc) {
    // case 0 - movn
    case (0):
      operand = (~operand) & mask;
      break;

      // case 2 - movz
    case (2):
      operand &= mask;
      break;

      // case 3 - movk
    case (3):
      uint64_t rd_value = state->registers[dec_inf->rd];
      uint64_t clear_mask = ((uint64_t) FIRST_16_BITS) << (dec_inf->hw * 16);
      rd_value = (rd_value & ~clear_mask) | operand;
      operand = rd_value & mask;
      break;
    default:
      fprintf(stderr, "Unknown instruction");
  }

  // write back to the register rd
  if (dec_inf->rd < ZR) {
    state->registers[dec_inf->rd] = operand;
  }
}


void executeDPIImm(state_t *state) {
  const decoded_t *dec_inf = state->decode_info;
  const uint64_t mask = dec_inf->sf? ALL_64_BITS : FIRST_32_BITS;
  const int r_width = dec_inf->sf? 64 : 32;
  if (dec_inf->is_Arith) {
    executeDPIImmArith(state, r_width, mask);
  } else if (dec_inf->is_WMove) {
    executeDPIImmWideMove(state, r_width, mask);
  } else {
    fprintf(stderr, "unknown instruction");
  }
}

void executeDPIReg(state_t *state) {
  decoded_t *info = state->decode_info;
  int64_t rn_val = state->registers[info->rn];
  uint64_t rm_val = state->registers[info->rm];
  int64_t op2 = rm_val;
  uint64_t carry =  0;
  int64_t result = 0;
  int set_pflags = 0;

  if (info->sf == 0) {
    rn_val &= FIRST_32_BITS;
    rm_val &= FIRST_32_BITS;
  }

  uint8_t width = (info->sf == 0) ? 32 : 64;

  uint8_t shift_type = (state->instruction >> 22) & 0x3;
  uint8_t shift_amt = info->operand;

  switch (shift_type) {
    // LSL
    case 0: op2 = rm_val << shift_amt; break;
      // LSR
    case 1: op2 = rm_val >> shift_amt; break;
      // ASR
    case 2: op2 = ((int64_t)rm_val) >> shift_amt; break;
      // ROR
    case 3:
      if (info->is_BL) {
        op2 = (rm_val >> shift_amt) | (rm_val << (width - shift_amt));
      }
      break;
  }

  if (info->is_Arith) {
    switch (info->opc) {
      case 0:
        result = rn_val + op2;
        break;
      case 1:
        result = rn_val + op2;
        set_pflags = 1;
        carry = ((uint64_t)rn_val + (uint64_t)op2) < rn_val ? 1 : 0;
        break;
      case 2:
        result = rn_val - op2;
        break;
      case 3:
        result = rn_val - op2;
        set_pflags = 1;
        carry = (uint64_t)rn_val < (uint64_t)op2 ? 1 : 0;
        break;
    }
  } else if (info->is_BL) {
    uint8_t N_bit = info->opr & 0x1;
    if (N_bit) op2 = ~op2;

    switch (info->opc) {
      case 0: result = rn_val & op2; break;
      case 1: result = rn_val | op2; break;
      case 2: result = rn_val ^ op2; break;
      case 3:
        result = rn_val & op2;
        set_pflags = 1;
        break;
    }
  } else if (info->is_Mul) {
    uint64_t ra_val = state->registers[info->ra];

    if (info->sf == 0) {
      ra_val &= FIRST_32_BITS;
    }

    uint8_t x_bit = (info->operand >> 5) & 0x1;
    switch (x_bit) {
      case 0: result = info->ra + (rn_val * rm_val); break;
      case 1: result = info->ra - (rn_val * rm_val); break;
    }
  }

  if (info->sf == 0) {
    result &= FIRST_32_BITS;
  }

  if (info->rd != ZR) {
    state->registers[info->rd] = result;
  }

  if (set_pflags) {
    uint64_t pstate = state->registers[PSTATE];

    if ((result >> (width - 1)) & 1) {
      pstate |= N;
    } else {
      pstate &= ~N;
    }

    if (result == 0) {
      pstate |= Z;
    } else {
      pstate &= ~Z;
    }

    if (info->is_Arith) {
      if (carry) {
        pstate |= C;
      } else {
        pstate &= ~C;
      }

      int64_t signed_rn, signed_res, signed_op2;
      if (info->sf == 0) {
        signed_rn = (int32_t) rn_val;
        signed_res = (int32_t) result;
        signed_op2 = (int32_t) op2;
      } else {
        signed_rn = (int64_t) rn_val;
        signed_res = (int64_t) result;
        signed_op2 = (int64_t) op2;
      }

      if (info->opc == 1) {
        if (signed_rn > 0 && signed_op2 > 0 && signed_res < 0) {
          pstate |= V;
        } else if (signed_rn < 0 && signed_op2 < 0 && signed_res > 0) {
          pstate |= V;
        } else {
          pstate &= ~V;
        }
      } else if (info->opc == 3) {
        if (signed_rn < 0 && signed_op2 > 0 && signed_res > 0) {
          pstate |= V;
        } else if (signed_rn > 0 && signed_op2 <0 && signed_res < 0) {
          pstate |= V;
        } else {
          pstate &= ~V;
        }
      }

    } else if (info->is_BL) {
      pstate &= ~(C | V);
    }
  }
}


void execSDT(state_t *state) {
  uint32_t instr = state->instruction;
  decoded_t *dec_inf = state->decode_info;
  uint64_t *regs = state->registers;
  uint8_t *mem = state->memory;
  uint64_t address = addMode(state);
  // First need to separate between Load Lit and SDT
  uint8_t isSDT = instr >> 31;
  uint8_t target = dec_inf->rt;
  uint8_t isLoad = dec_inf->L;
  uint8_t sf = dec_inf->sf;
  // Check if 32bit or 64bit load/store
  int end = sf ? 8 : 4;
  if (isSDT) { // SDT
    if (isLoad) {
      // Load the register with value from address
      regs[target] = loadReg(mem, address, end);
    }
    else { // Store Instr
      // Store value from reg into address in mem
      storeMem(mem, address, end, regs[target]);
    }
  }
  else { // Load Literal
    // Load the register with value from address
    regs[target] = loadReg(mem, address, end);
  }
}