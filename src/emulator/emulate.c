#include <stdlib.h>
#include <stdint.h>
#include <stdio.h>
#include "definitions.h"
#include "decode_funcs.h"
#include "execute_funcs.h"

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

void fetch(state_t *state) {
  if (state->registers[PC] >= MEMORY_SIZE - 3) {
    state->terminated = 1;
    fprintf(stderr, "PC address out of memory range");
    return;
  }
  uint32_t instruction = state->memory[state->registers[PC]] |
                         state->memory[state->registers[PC] + 1] << 8  |
                         state->memory[state->registers[PC] + 2] << 16 |
                         state->memory[state->registers[PC] + 3] << 24;
  state->instruction = instruction;
  state->fetched = 1;
}


void decode(state_t *state) {
  decodeGroup(state);
  void (*decodeFuncs[4]) (state_t*) = {decodeBranch, decodeSDT, decodeDPIReg, decodeDPIImm};
  decodeFuncs[state->instr_type] (state);
  state->decoded = 1;
}


void execute(state_t *state) {
  void (*executeFuncs[4]) (state_t*) = {executeBranch, execSDT, executeDPIReg, executeDPIImm};
  executeFuncs[state->instr_type] (state);
  state->fetched = 0;
  state->decoded = 0;
}

int main(int argc, char **argv) {
  state_t *state = newState();

  loadBinary(state, argv[1]);

  while (!(state->terminated)) {
    fetch(state);
    incrementPC(state);
    if (state->fetched) {
      decode(state);
    }
    if (state->decoded) {
      execute(state);
    }
  }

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
