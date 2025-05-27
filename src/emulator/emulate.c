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
    decodeDPIReg( state );
  } else if (((instruction >> 26) & 0x7) == 0x4) {
    state->instr_type = DPI_IMM;
  }
}

void decodeDPIReg(state_t *state) {
  decoded_t *info = state->decode_info;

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
    int x = (info->operand >> 5) & 0x1;
  } else {
    fprintf(stderr, "Undefined Instruction\n");
  }

  uint8_t shift = (instruction >> 22) & 0x3;
  uint8_t N = (instruction >> 21) & 0x1;

  // Can add more fields to support
  // the shift type at decode rather than at execute
  //info->shift_type = shift;
  //info->N = N;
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
