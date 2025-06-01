#include <stdlib.h>
#include <stdint.h>
#include <stdio.h>
#include "definitions.h"
#include "execute_funcs.h"
#include "utility_funcs.h"

void executeBranch(state_t *state) {
  fprintf(stderr, "In executeBranch\n");
  if (state->decode_info->is_Reg) {
    fprintf(stderr, "isReg branch of execBranch\n");
    uint64_t newPC = state->registers[state->decode_info->xn];
	fprintf(stderr, "newPC = %lx\n", newPC);
	fprintf(stderr, "oldPC before update = %lx\n", state->registers[PC]);
    state->registers[PC] = newPC;
  } else if (state->decode_info->is_Cond) {
	fprintf(stderr, "isCond branch of execBranch\n");
    if (checkCond(state)) {
      state->registers[PC] += state->decode_info->offset - 4;
    }
  } else {
    state->registers[PC] += state->decode_info->offset - 4;
  }
}


void executeDPIImmArith(state_t *state, int r_width, const uint64_t mask) {
  const decoded_t *dec_inf = state->decode_info;
  const uint64_t rn_value = state->registers[dec_inf->rn];
  uint64_t operand_2 = dec_inf->operand;
  uint64_t res = 0;
  uint64_t bit32 = r_width == 32 ? 1 : 0;
  uint64_t carry = 0;

  int set_pflags = 0;

  // shifting the operand if needed
  if (dec_inf->sh) {
    operand_2 <<= 12;
  }

  // doing the appropriate operation based on the opc
  switch (dec_inf->opc) {
    case (0):
      res = (rn_value + operand_2) & mask;
      break;

    case (1):
      res = (rn_value + operand_2) & mask;
      set_pflags = 1;
      if (bit32) {
        carry = ((uint32_t)rn_value + (uint32_t)operand_2) < (uint32_t)rn_value ? 1 : 0;
      } else {
        carry = (rn_value + operand_2) < rn_value ? 1 : 0;
      }
      break;

    case (2):
      res = (rn_value - operand_2) & mask;
      break;

    case (3):
      res = (rn_value - operand_2) & mask;
      set_pflags = 1;
      if (bit32) {
        carry = ((uint32_t)rn_value < (uint32_t)operand_2) ? 0 : 1;
      } else {
        carry = rn_value < operand_2 ? 0 : 1;
      }
      break;

    default:
      fprintf(stderr, "Unknown Instruction");
  }

  // first set the condition flags if we need to
  if (set_pflags) {
    // first set a temp pstate value to 0 (clear everything)
    uint64_t temp_pstate = 0;

    // checking the MSB of res (sign bit) for Nflag
    temp_pstate =(res >> (r_width - 1) & FIRST_BIT)?temp_pstate|N: temp_pstate;
    temp_pstate = res == 0 ? temp_pstate | Z : temp_pstate;
    temp_pstate = carry ? temp_pstate | C : temp_pstate;
    // int c_flag = 0;
    int v_flag = 0;

    // now to check for unsigned overflow/underflow for Cflag
    // if (dec_inf->opc == 1 && (res < rn_value || res < operand_2)) {
    //   c_flag = 1;
    // } else if (dec_inf->opc == 3) {
    //   c_flag = 1;
    //   if (rn_value < operand_2) {
    //     c_flag = 0;
    //   }
    // }

    int64_t srn_val, sop2, sres;

    if (bit32) {
      srn_val = (int32_t)rn_value;
      sop2    = (int32_t)operand_2;
      sres    = (int32_t)res;
    } else {
      srn_val = rn_value;
      sop2    = operand_2;
      sres    = res;
    }

    // now to check for signed overflow/underflow for Vflag
    if (dec_inf->opc == 1) {
      if ((srn_val > 0 && sop2 > 0 && sres < 0) ||
        (srn_val < 0 && sop2 < 0 && sres > 0)) {
        v_flag = 1;
      }
    } else {
      if ((srn_val > 0 && sop2 < 0 && sres < 0) ||
        (srn_val < 0 && sop2 > 0 && sres > 0)) {
        v_flag = 1;
      }
    }

    // if (rn_value > 0 && operand_2 > 0 && res < 0) {
    //   v_flag = 1;
    // } else if (rn_value < 0 && operand_2 < 0 && res > 0) {
    //   v_flag = 1;
    // }

    // now we need to set pstate register
    // if (c_flag) {
    //   temp_pstate |= C;
    // }
    if (v_flag) {
      temp_pstate |= V;
    }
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
  uint64_t res = 0;

  switch (dec_inf->opc) {
    // case 0 - movn
    case (0):
      res = (~operand) & mask;
      break;

      // case 2 - movz
    case (2):
      res = operand & mask;
	  fprintf(stderr, "In movz. res is %lx\n", res);
      break;

      // case 3 - movk
    case (3): {
      uint64_t rd_value = state->registers[dec_inf->rd] & mask;
      uint64_t clear_mask = ((uint64_t) FIRST_16_BITS) << (dec_inf->hw * 16);
      res = (rd_value & ~clear_mask) | (operand & clear_mask);
      res &= mask;
	  fprintf(stderr, "In movk. res is %lx\n", res);
      break;
    }
    default:
      fprintf(stderr, "Unknown instruction");
  }

  // write back to the register rd
  if (dec_inf->rd < ZR) {
    state->registers[dec_inf->rd] = res;
  }
}


void executeDPIImm(state_t *state) {
  fprintf(stderr, "In executeDPIImm\n");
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
  uint64_t rn_val = state->registers[info->rn];
  uint64_t rm_val = state->registers[info->rm];
  uint64_t op2 = rm_val;
  uint64_t carry =  0;
  uint64_t result = 0;
  int set_pflags = 0;
  int bit32 = info->sf == 0;

  // if (bit32) {
  //   rn_val &= FIRST_32_BITS;
  //   rm_val &= FIRST_32_BITS;
  // }

  const uint8_t width = (bit32) ? 32 : 64;

  uint8_t shift_type = (info->opr >> 1) & 0x3;
  uint64_t shift_amt = info->operand & (width - 1);

  switch (shift_type) {
    case 0: // LSL
      if (bit32) {
        op2 = ((uint32_t)rm_val << shift_amt) & FIRST_32_BITS;
      } else {
        op2 = rm_val << shift_amt;
      }
      break;
    case 1: // LSR
      if (bit32) {
        op2 = ((uint32_t)rm_val) >> shift_amt;
      } else {
        op2 = rm_val >> shift_amt;
      }
      break;
    case 2: // ASR
      if (bit32) {
        op2 = ((int32_t)rm_val) >> shift_amt;
      } else {
        op2 = ((int64_t)rm_val) >> shift_amt;
      }
      break;
      // ROR
    case 3:
      if (info->is_BL) {
        if (bit32) {
          op2 = ((uint32_t)rm_val >> shift_amt) | ((uint32_t)rm_val << (32 - shift_amt));
          op2 &= FIRST_32_BITS;
        } else {
          op2 = (rm_val >> shift_amt) | (rm_val << (64 - shift_amt));
        }
      }
      break;
    default:
      fprintf(stderr, "Undefined Instruction");
  }

  // if (bit32) {
  //   op2 &= FIRST_32_BITS;
  // }

  if (info->is_Arith) {
    switch (info->opc) {
      case 0:
        result = rn_val + op2;
        break;
      case 1:
        result = rn_val + op2;
        set_pflags = 1;
        if (bit32) {
          carry = ((uint32_t)rn_val + (uint32_t)op2) < (uint32_t)rn_val ? 1 : 0;
        } else {
          carry = (rn_val + op2) < rn_val ? 1 : 0;
        }
        break;
      case 2:
        result = rn_val - op2;
        break;
      case 3:
        result = rn_val - op2;
        set_pflags = 1;
        if (bit32) {
          carry = ((uint32_t)rn_val < (uint32_t)op2) ? 0 : 1;
        } else {
          carry = rn_val < op2 ? 0 : 1;
        }
        break;
      default:
        fprintf(stderr, "Undefined Instruction");
    }
  } else if (info->is_BL) {
    int N_bit = info->opr & 0x1;
    if (N_bit) op2 = ~op2;

    switch (info->opc) {
      case 0: result = rn_val & op2; break;
      case 1: result = rn_val | op2; break;
      case 2: result = rn_val ^ op2; break;
      case 3:
        result = rn_val & op2;
        set_pflags = 1;
        break;
      default:
        fprintf(stderr, "Undefined Instruction");
    }
  } else if (info->is_Mul) {
    uint64_t ra_val = state->registers[info->ra];

    // if (bit32) {
    //   ra_val &= FIRST_32_BITS;
    // }

    uint8_t x_bit = (info->operand >> 5) & 0x1;
    switch (x_bit) {
      case 0: result = ra_val + (rn_val * rm_val); break;
      case 1: result = ra_val - (rn_val * rm_val); break;
      default:
        fprintf(stderr, "Undefined Instruction");
    }
  }

  if (bit32) {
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

      int64_t srn_val, sop2, sres;

      if (bit32) {
        srn_val = (int32_t)rn_val;
        sop2    = (int32_t)op2;
        sres    = (int32_t)result;
      } else {
        srn_val = rn_val;
        sop2    = op2;
        sres    = result;
      }

      if (info->opc == 1) {
        if ((srn_val > 0 && sop2 > 0 && sres < 0) ||
         (srn_val < 0 && sop2 < 0 && sres > 0)) {
          pstate |= V;
         } else {
           pstate &= ~V;
         }
      } else {
        if ((srn_val > 0 && sop2 < 0 && sres < 0) ||
          (srn_val < 0 && sop2 > 0 && sres > 0)) {
          pstate |= V;
        } else {
          pstate &= ~V;
        }
      }

      // if ((srn_val > 0 && sop2 > 0 && sres < 0) ||
      //   (srn_val < 0 && sop2 < 0 && sres > 0)) {
      //   pstate |= V;
      //   } else {
      //     pstate &= ~V;
      //   }

    } else { //if (info->is_BL)
      pstate &= ~C;
      pstate &= ~V;
    }
    state->registers[PSTATE] = pstate;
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
  uint8_t isReg = (instr >> 21) & FIRST_BIT;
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
  if (!dec_inf->U && !isReg) {
    uint64_t base = regs[dec_inf->xn];
    uint64_t simm9 = (instr >> 12) & FIRST_9_BITS;
    int64_t offset = signExtend(simm9, 9);

    // Only do write-back if post-indexed
    uint8_t I = (instr >> 11) & FIRST_BIT;
    if (I == 0) {
      regs[dec_inf->xn] = base + offset;
      fprintf(stderr, "Post-indexed writeback applied: xn = %016lx\n", regs[dec_inf->xn]);
    }
  }
}