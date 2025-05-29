#include <stdlib.h>
#include <stdint.h>
#include <stdio.h>
#include "definitions.h"



state_t *newState() {
  state_t *state = malloc(sizeof(state_t));

  state->registers = calloc(NUM_REGISTERS, sizeof(uint64_t));
  state->memory = calloc(MEMORY_SIZE, sizeof(uint8_t));
  state->decode_info = malloc(sizeof(decoded_t));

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
  printf("PSTATE: %016x\n", state->registers[PSTATE]);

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
    stderr("File does not exist.");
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

void decodeGroup(state_t *state) {
  uint32_t instruction = state->instruction;

  // check if instruction is halt
  if (instruction == 0x8a000000) {
    state->terminated = 1;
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
    // first clear all the bits of PSTATE register
    uint64_t temp_pstate = state->registers[PSTATE];
    temp_pstate &= ~(N | Z | C | V);

    // checking the MSB of res (sign bit) for Nflag
    int n_flag = (res >> (r_width - 1) & FIRST_BIT);
    int z_flag = res == 0;
    int c_flag = 0;
    int v_flag = 0;

    // now to check for unsigned overflow/underflow for Cflag
    if (dec_inf->opc == 1 && (res < rn_value || res < operand_2)) {
      c_flag = 1;
    } else if (dec_inf->opc == 4 && (res > rn_value || res > operand_2)) {
      c_flag = 1;
    }

    // now to check for signed overflow/underflow for Vflag
    if (rn_value > 0 && operand_2 > 0 && res < 0) {
      v_flag = 1;
    } else if (rn_value < 0 && operand_2 < 0 && res > 0) {
      v_flag = 1;
    }

    // now we need to set pstate register
    if (n_flag) {
      temp_pstate |= N;
    }
    if (z_flag) {
      temp_pstate |= Z;
    }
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

  // Also need to consider how to store all decoded info, potentially
  // have a struct within the state struct for decoded info.
  // This means that we can then just call the correct execute function
  // and pass in the state, which will contain the 'decoded' struct that has
  // all relevant information.
}



int main(int argc, char **argv) {
  state_t *state = newState();

  loadBinary(state, argv[1]);

/* while (!(state->terminated)) {
    if (state->fetched) {
      decode(state);
    } else {
      fetch(state);
    }
  } */

  printState(state);
  free(state);
  return EXIT_SUCCESS;
}
