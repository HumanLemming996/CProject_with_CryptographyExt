#include <stdlib.h>
#include <stdint.h>
#include <stdio.h>

#define NUM_REGISTERS 35
#define MEMORY_SIZE 2097152
#define PC_INCREMENT 4

#define ZR 31
#define PC 32
#define SP 33
#define PSTATE 34 //need to define a way to set each state

typedef struct cpu_state {
  uint64_t *registers;
  uint8_t *memory;

  uint32_t fetched;
} state_t;

state_t *newState() {
  state_t *state = malloc(sizeof(state_t));

  state->registers = calloc(NUM_REGISTERS, sizeof(uint64_t));
  state->memory = calloc(MEMORY_SIZE, sizeof(uint8_t));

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
  FILE *binary_file;
  binary_file = fopen(fileName, "rb");

  fseek(binary_file, 0, SEEK_END);  // sets pointer to end of file
  long length = ftell(binary_file);             // stores index value at end
  fseek(binary_file, 0, SEEK_SET);  // returns pointer to start

  fread(state->memory, 1, length, binary_file);
  fclose(binary_file);
}

uint32_t fetchInstruction(state_t *state) {
  uint32_t instruction = state->memory[state->registers[PC]] |
                         state->memory[state->registers[PC] + 1] << 8 |
                         state->memory[state->registers[PC] + 2] << 16 |
                         state->memory[state->registers[PC] + 3] << 24;
  state->fetched = instruction;
  return instruction;
}


void incrementPC(state_t *state) {
  state->registers[PC] += PC_INCREMENT;
}

int main(int argc, char **argv) {
  state_t *state = newState();

  printState(state);

  return EXIT_SUCCESS;
}
