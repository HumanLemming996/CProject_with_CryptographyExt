#include <stdlib.h>
#include <stdint.h>
#include <stdio.h>
#include "definitions.h"
#include "io_funcs.h"

/*
 * Outputs the current state of the emulator in the format outlined by the spec
 */
void printState(state_t *state) {
  printf("Registers:\n");
  for (int i = 0; i<31; i++) {
	// Needed to be lx since unsigned long
    printf("X%02d= %016llx\n", i, state->registers[i]);
  }

  printf("PC= %016llx\n", state->registers[PC]);
  printf("PSTATE: ");
  uint64_t PSTATE_Reg = state->registers[PSTATE];
  printf(PSTATE_Reg & N ? "N" : "-");
  printf(PSTATE_Reg & Z ? "Z" : "-");
  printf(PSTATE_Reg & C ? "C" : "-");
  printf(PSTATE_Reg & V ? "V\n" : "-\n");

  printf("Non-zero Memory:\n");
  uint32_t i = 0;
  while (i < MEMORY_SIZE - 3) {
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

/*
 * Reads a binary file, of name fileName and stores all bytes in emulator memory
 */
void loadBinary(state_t *state, char* fileName) {
  FILE *binary_file = fopen(fileName, "rb");
  if (binary_file == NULL) {
    fprintf(stderr, "Error: File does not exist\n");
    exit(EXIT_FAILURE);
  }

  fseek(binary_file, 0, SEEK_END);  // sets pointer to end of file
  long length = ftell(binary_file);             // stores index value at end
  fseek(binary_file, 0, SEEK_SET);  // returns pointer to start

  fread(state->memory, 1, length, binary_file);
  fclose(binary_file);
}