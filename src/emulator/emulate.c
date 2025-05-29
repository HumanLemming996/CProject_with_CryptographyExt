#include <stdlib.h>
#include <stdint.h>
#include <stdio.h>
#include "definitions.h"



state_t *newState() {
  state_t *state = malloc(sizeof(state_t));

  state->registers = calloc(NUM_REGISTERS, sizeof(uint64_t));
  state->memory = calloc(MEMORY_SIZE, sizeof(uint8_t));
  state->decode_info = malloc(sizeof(decoded_t));

  state->registers[PSTATE] |= Z;

  state->instruction = 0;

  state->fetched = 0;
  state->decoded = 0;
  state->terminated = 0;

  return state;
}

void printState(state_t *state) {
  printf("Registers:\n");
  for (int i = 0; i<31; i++) {
    printf("X%02d: %016x\n", i, state->registers[i]);
  }

  printf("PC: %016x\n", state->registers[PC]);
  printf("PSTATE: ");
  uint64_t PSTATE_Reg = state->registers[PSTATE];
  printf(PSTATE_Reg & N ? "N" : "-");
  printf(PSTATE_Reg & Z ? "Z" : "-");
  printf(PSTATE_Reg & C ? "C" : "-");
  printf(PSTATE_Reg & V ? "V\n" : "-\n");

  printf("Non-zero Memory:\n");
  uint32_t i = 0;
  while (i < MEMORY_SIZE/4) {
    //little-endian so LSB stored in first address
    uint32_t currMemoryBlock = state->memory[i] |
                               state->memory[i+1] << 8 |
                               state->memory[i+2] << 16 |
                               state->memory[i+3] << 24;

    if (currMemoryBlock != 0) {
      printf("%08x: %08x\n", i, currMemoryBlock);
    }
    i += 4;
  }
}

void loadBinary(state_t *state, char* fileName) {

  FILE *binary_file = fopen(fileName, "rb");
  if (binary_file == NULL) {
    fprintf(stderr, "Error: File does not exist.\n");
    exit(EXIT_FAILURE);
  }

  fseek(binary_file, 0, SEEK_END);  // sets pointer to end of file
  long length = ftell(binary_file);             // stores index value at end
  fseek(binary_file, 0, SEEK_SET);  // returns pointer to start

  fread(state->memory, 1, length, binary_file);
  fclose(binary_file);
}

void incrementPC(state_t *state) {
  state->registers[PC] += PC_INCREMENT;
}

uint32_t fetchInstruction(state_t *state) {
  uint32_t instruction = state->memory[state->registers[PC]] |
                         state->memory[state->registers[PC] + 1] << 8  |
                         state->memory[state->registers[PC] + 2] << 16 |
                         state->memory[state->registers[PC] + 3] << 24;
  state->instruction = instruction;
  incrementPC(state);
  state->fetched = 1;
  return instruction;
}

int checkCond(state_t *state) {
  uint64_t PSTATE_Reg = state->registers[PC];
  int ZFlag = (PSTATE_Reg & Z) ? 1 : 0;
  int NFlag = (PSTATE_Reg & N) ? 1 : 0;
  int VFlag = (PSTATE_Reg & V) ? 1 : 0;
  switch (state->decode_info->cond) {
    case 0x0:
      if (ZFlag) {
        return 1;
      }
    case 0x1:
      if (!ZFlag) {
        return 1;
      }
    case 0xA:
      if (NFlag == VFlag) {
        return 1;
      }
    case 0xB:
      if (NFlag != VFlag) {
        return 1;
      }
    case 0xC:
      if (!ZFlag & (NFlag == VFlag)) {
        return 1;
      }
    case 0xD:
      if (ZFlag | (NFlag != VFlag)) {
        return 1;
      }
    case 0xE:
      return 1;
    default:
      fprintf(stderr, "Unknown branch condition");
      state->terminated = 1;
      return 0;
  }
}

void executeBranch(state_t *state) {
  if (state->decode_info->is_Reg) {
    uint64_t newPC = state->registers[state->decode_info->xn];
    state->registers[PC] = newPC;
  } else if (state->decode_info->is_Cond) {
    if (checkCond(state)) {
      state->registers[PC] += state->decode_info->offset;
    }
  } else {
    state->registers[PC] += state->decode_info->offset;
  }
}

void execute(state_t *state) {
  // void (*executeFuncs[4]) (state_t) = {executeBranch, decodeSDT, decodeDPI_Reg, decodeDPI_Imm}
  // decodeFuncs[state->instr_type] (state);
}

void decodeBranch(state_t *state) {
  uint32_t instruction = state->instruction;
  switch ((instruction & 0xE0000000) >> 29) {
    case 0x6:
      state->decode_info->xn = (instruction >> 5) & 0x1F;
      state->decode_info->is_Reg = 1;
      state->decoded = 1;
      break;
    case 0x2:
      int32_t simm19 = (int32_t)(instruction << 8) >> 13;
      state->decode_info->offset = (int64_t)simm19 * 4;
      state->decode_info->cond = instruction & 0xF;
      state->decode_info->is_Cond = 1;
      state->decoded = 1;
      break;
    case 0x0:
      int32_t simm26 = (int32_t)(instruction << 6) >> 6;
      state->decode_info->offset = (int64_t)simm26 * 4;
      state->decoded = 1;
      break;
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
  } else if (((instruction >> 26) & 0x7) == 0x5) {
    state->instr_type = BRANCH;
  } else if (((instruction >> 25) & 0x5) == 0x4) {
     state->instr_type = SDT;
  } else if (((instruction >> 25) & 0x7) == 0x5) {
    state->instr_type = DPI_REG;
    decodeDPIReg( state );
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
      const uint32_t hw = (instruction >> 21) & FIRST_BIT;
      // in 32 bit mode hw can only be 0 or 1
      if (!dec_inf->sf && hw > 1) {
        fprintf(stderr, "unknown instruciton");
      }
      dec_inf->operand = operand;
      dec_inf->hw = hw;
    }
  }
}

void executeDPIImmArith(state_t *state, int r_width, const uint64_t mask) {
  const decoded_t *dec_inf = state->decode_info;
  const int64_t rn_value = state->registers[dec_inf->rn];
  uint64_t operand_2 = dec_inf->operand;
  int64_t res = 0;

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
      break;

    case (2):
      res = (rn_value - operand_2) & mask;
      break;

    case (3):
      res = (rn_value - operand_2) & mask;
      set_pflags = 1;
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
    int c_flag = 0;
    int v_flag = 0;

    // now to check for unsigned overflow/underflow for Cflag
    if (dec_inf->opc == 1 && (res < rn_value || res < operand_2)) {
      c_flag = 1;
    } else if (dec_inf->opc == 3 && (res > rn_value || res > operand_2)) {
      c_flag = 1;
    }

    // now to check for signed overflow/underflow for Vflag
    if (rn_value > 0 && operand_2 > 0 && res < 0) {
      v_flag = 1;
    } else if (rn_value < 0 && operand_2 < 0 && res > 0) {
      v_flag = 1;
    }

    // now we need to set pstate register
    if (c_flag) {
      temp_pstate |= C;
    }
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

void decode(state_t *state) {
  decodeGroup(state);
  // After decoding group type we can call group-specific functions
  // using functions pointers.
  // Maybe have instruction group as an enum, then we can use function pointers
  // to call a specific function???

  // void (*decodeFuncs[4]) (state_t) = {decodeBranch, decodeSDT, decodeDPI_Reg, decodeDPI_Imm};
  // decodeFuncs[state->instr_type] (state);

  // Also need to consider how to store all decoded info, potentially
  // have a struct within the state struct for decoded info.
  // This means that we can then just call the correct execute function
  // and pass in the state, which will contain the 'decoded' struct that has
  // all relevant information.
}

/* Sign extend an nbit binary value to 64bits
*  Value is the bin value to be extended. Bits is the number of bits the value is in.
*/
int64_t signExtend(uint64_t value, int bits) {
  if (bits >= 64 || bits <= 0) return (int64_t)value; // Value is already 64 bit or bits is not in range

  uint64_t msb = value >> (bits-1);
  uint64_t ones = ~(0ULL); // 64 bit number with all bits as one
  uint64_t mask = ones << bits;
  if (msb == 0) {
    // if msb is 0, all top bits are already 0 so just return value after casting
    return (int64_t)value;
  } else {
    // MSB is 1 so extend bits with 1. Since mask contain the top bits with 1, use OR with value and mask
    return (int64_t)(value | mask);
  }
}

// 2 Helper funcs to store and load depending on sf:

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
        carry = (uint64_t)rn_val >= (uint64_t)op2 ? 1 : 0;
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

      if (rn_val > 0 && op2 > 0 && result < 0) {
        pstate |= V;
      } else if (rn_val < 0 && op2 < 0 && result > 0) {
        pstate |= V;
      } else {
        pstate &= ~V;
      }

    } else if (info->is_BL) {
      pstate &= ~(C | V);
    }
  }
}
// storeMem takes in memory pointer, the value from reg, an address and sf.
// Then based on sf determine number of memory spaces for the value to be stored
void storeMem(uint8_t *mem, uint64_t address, int end, uint64_t value) {
  // Error if the final address that will be accessed, mem[address+end] is out of bounds. Exit func.
  if (address + end > MEMORY_SIZE) {
    fprintf(stderr, "Out of mem\n");
    exit(EXIT_FAILURE);
  }
  // Put LSB in mem[address]
  for (int i = 0; i<end; i++) {
    mem[address + i] = (value >> (8*i)) & FIRST_8_BITS;
  }
}

// loadReg takes in mem ptr, address and sf.
// Traverse the adjacent mem spaces of the address and return a value which can be placed into the reg.
uint64_t loadReg(uint8_t *mem, uint64_t address, int end) {
  // Error if the final address that will be accessed, mem[address+end] is out of bounds. Exit func.
  if (address + end > MEMORY_SIZE) {
    fprintf(stderr, "Out of mem\n");
    exit(EXIT_FAILURE);
  }
  uint64_t value = 0;
  // Add each byte one by one to value - little endian
  for (int i = 0; i<end; i++) {
    // In each loop shift by 8b to left and add the bits in the mem location to value
    value |= (uint64_t)(mem[address + i]) << (8*i);
  }
  return value;
}

// Given a state which has decoded an SDT instr, address is returned, separating the addressing mode logic.
uint64_t addMode(state_t *state) {
  uint32_t instr = state->instruction;
  decoded_t *dec_inf = state->decode_info;
  uint64_t *regs = state->registers;
  uint8_t isSDT = instr >> 31;
  uint64_t address;

  if (isSDT) {
    // Single Data Transfer
    uint64_t base = regs[dec_inf->xn];
    uint8_t isReg = (instr >> 21) & FIRST_BIT;
    if (dec_inf->U == 1) { // Unsigned Immediate Offset
      uint64_t imm12 = (instr >> 10) & FIRST_12_BITS;
      // if 64bit reg, return address as base + (imm12*8). If 32bit, return base + (imm12*4)
      address = (dec_inf->sf == 1) ? (imm12 << 3) + base : (imm12 << 2) + base;
    } else if (isReg) { // Register Offset
      uint8_t xm = (instr >> 16) & FIRST_5_BITS;
      // address = xn+xm
      address = base + regs[xm];
    } else { // Pre/Post Indexed
      uint8_t I = (instr >> 11) & FIRST_BIT;
      uint64_t simm9 = (instr >> 12) & FIRST_9_BITS;
      int64_t offset = signExtend(simm9, 9);
      if (I==1) {
        address = base + offset;
      } else {
        address = base;
      }
      // Set xn = xn + offset - write back after address known
      regs[dec_inf->xn] = base + offset;
    }
  } else { // Literal Load
    uint64_t simm19 = (instr >> 5) & FIRST_19_BITS;
    address = (signExtend(simm19, 19) << 2) + regs[PC];
  }
  return address;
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
int main(int argc, char **argv) {
  state_t *state = newState();

  loadBinary(state, argv[1]);

/* while (!(state->terminated)) {
    if (state->decoded) {
      execute(state);
    } else if (state->fetched) {
      decode(state);
    } else {
      fetch(state);
    }
  } */

  if (argc > 1) {
    FILE *fptr = freopen(argv[1], "w", stdout);
    if (fptr == NULL) {
      fprintf(stderr, "Failed to open output file");
    }
    printState(state);
    fclose(fptr);
  } else {
    printState(state);
  }
  free(state);
  return EXIT_SUCCESS;
}
