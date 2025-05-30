#include <stdlib.h>
#include <stdint.h>
#include <stdio.h>
#include "definitions.h"
#include "decode_funcs.h"
#include "execute_funcs.h"
#include "io_funcs.h"
#include "utility_funcs.h"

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
  if (state->instr_type != HALT) {
    decodeFuncs[state->instr_type] (state);
    state->decoded = 1;
  }
}


void execute(state_t *state) {
  void (*executeFuncs[4]) (state_t*) = {executeBranch, execSDT, executeDPIReg, executeDPIImm};
  executeFuncs[state->instr_type] (state);
  state->fetched = 0;
  state->decoded = 0;
}

int main(int argc, char **argv) {
  state_t *state = newState();

  loadBinary(state, "C:/Users/kushm/Documents/Uni/PPTs/C Project/armv8_testsuite/test/expected_results/branch/b3_exp.bin");

  while (!(state->terminated)) {
    fetch(state);
    incrementPC(state);
    printf("%x\n", state->registers[PC]);
    if (state->fetched) {
      decode(state);
    }
    if (state->decoded) {
      execute(state);
    }
  }

  if (argc > 1) {
    char fileName[100];
    snprintf(fileName, sizeof(fileName), "%s.out", argv[1]);
    FILE *fptr = freopen(fileName, "w", stdout);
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
