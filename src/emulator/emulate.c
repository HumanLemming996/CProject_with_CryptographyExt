#include <stdlib.h>
#include <stdint.h>
#include <stdio.h>
#include <assert.h>
#include "definitions.h"
#include "decode_funcs.h"
#include "execute_funcs.h"
#include "io_funcs.h"
#include "utility_funcs.h"

void incrementPC(state_t *state) {
  state->registers[PC] += PC_INCREMENT;
}

/*
 * The fetch function retrieves the next instruction from memory
 * and stores it in the state
 */

void fetch(state_t *state) {
  if (state->registers[PC] >= MEMORY_SIZE - 3) {
    state->terminated = 1;
    fprintf(stderr, "PC address out of memory range\n");
    return;
  }
  uint32_t instruction = state->memory[state->registers[PC]] |
                         state->memory[state->registers[PC] + 1] << 8  |
                         state->memory[state->registers[PC] + 2] << 16 |
                         state->memory[state->registers[PC] + 3] << 24;
  state->instruction = instruction;
  state->fetched = 1;
}

/*
 * The decode and execute functions use the instruction type enum to
 * call the respective function for each type, using function pointers.
 */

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
    FILE *fptr = freopen(argv[2], "w", stdout);
    if (fptr == NULL) {
      fprintf(stderr, "Failed to open output file\n");
      exit(EXIT_FAILURE);
    }
    printState(state);
    fclose(fptr);
  } else {
    printState(state);
  }
  freeMem(state);
  return EXIT_SUCCESS;
}
