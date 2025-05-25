#include <stdlib.h>
#include <stdint.h>
#include <stdio.h>

#define NUM_REGISTERS 35
#define MEMORY_SIZE 2097152

#define ZR 31
#define PC 32
#define SP 33
#define PSTATE 34 //need to define a way to set each state

typedef struct cpu_state {
  uint64_t *registers;
  uint16_t *memory;

} state_t;

state_t *newState() {
  state_t *state = malloc(sizeof(state_t));

  state->registers = calloc(NUM_REGISTERS, sizeof(uint64_t));
  state->memory = calloc(MEMORY_SIZE, sizeof(uint16_t));

  return state;
}

void loadData(state_t *state, char* fileName) {
  FILE *data_file;
  data_file = fopen(fileName, "rb");

  fseek(data_file, 0, SEEK_END);  // sets pointer to end of file
  long length = ftell(data_file);             // stores index value at end
  fseek(data_file, 0, SEEK_SET);  // returns pointer to start

  fread(state->memory, 1, length, data_file);
  fclose(data_file);
}

int main(int argc, char **argv) {
  return EXIT_SUCCESS;
}
