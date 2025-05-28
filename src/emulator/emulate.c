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
    fprintf(stderr, "File does not exist.");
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

void decodeSDT(state_t *state) {
  uint32_t instr = state->instruction;
  if (state->instr_type == SDT) {
    decoded_t *dec_inf = state->decode_info;
    dec_inf->sf = (instr >> 30) & 0x1;
    dec_inf->U = (instr >> 24) & 0x1;
    dec_inf->L = (instr >> 22) & 0x1;
    dec_inf->operand = (instr >> 10) & 0xFFF;
    dec_inf->xn = (instr >> 5) & 0x1F;
    dec_inf->rt = instr & 0x1F;
  }
}

void decode(state_t *state) {
  decodeGroup(state);
  decodeSDT(state);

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

// 2 Helper func to store and load depending on sf.
// storeMem takes in memory pointer, the value from reg, an address and sf. Then based on sf determine number of memory spaces for the value to be stored
// loadReg takes in mem ptr, address and sf. Traverse the adjacent mem spaces for address and return a value which can be placed into the reg.

void storeMem(uint8_t *mem, uint64_t address, int end, uint64_t value) {
  if (address + end > MEMORY_SIZE) {
    fprintf(stderr, "Out of mem\n");
    exit(EXIT_FAILURE);
  }
  for (int i = 0; i<end; i++) {
    mem[address + i] = (value >> (8*i)) & 0xFF;
  }
}

uint64_t loadReg(uint8_t *mem, uint64_t address, int end) {
  uint64_t value = 0;
  if (address + end > MEMORY_SIZE) {
    fprintf(stderr, "Out of mem\n");
    exit(EXIT_FAILURE);
  }
  // Add each byte one by one to value - little endian
  for (int i = 0; i<end; i++) {
    value = value | ((uint64_t)(mem[address + i]) << (8*i)) ;
  }
  return value;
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
  int end = sf ? 8 : 4;
  if (isSDT) { // SDT
    if (isLoad) {
      // Load Instr
      regs[target] = loadReg(mem, address, end);
	} else {
		  // Store Instr
      storeMem(mem, address, end, regs[target]);
	  }
  } else {
    // Load Literal
    regs[target] = loadReg(mem, address, end);
  }
}


/* Given a state which has decoded an SDT instr, address is returned, separating the addressing mode logic.
*
*/
uint64_t addMode(state_t *state) {
  uint32_t instr = state->instruction;
  decoded_t *dec_inf = state->decode_info;
  uint8_t isSDT = instr >> 31;
  uint64_t address; // To be found

  if (isSDT) {
    // Single Data Transfer
    uint64_t base = state->registers[dec_inf->xn];
    uint8_t isReg = (instr >> 21) & 0x1;
    if (dec_inf->U == 1) {                     // Unsigned Immediate Offset
      uint64_t imm12 = (instr >> 10) & 0xFFF;
      address = (dec_inf->sf == 1) ? (imm12 << 3) + base : (imm12 << 2) + base;
    } else if (isReg) {                        // Register Offset
      uint8_t xm = (instr >> 16) & 0x1F;
      address = base + state->registers[xm];
    } else {                                   // Pre/Post Indexed
      uint8_t I = (instr >> 11) & 0x1;
      uint64_t simm9 = (instr >> 12) & 0x1FF;
      int64_t offset = signExtend(simm9, 9);
      if (I==1) {
        address = base + offset;
      } else {
        address = base;
      }
      state->registers[dec_inf->xn] = base + offset;
    }
  } else {                                     // Literal Load
    uint64_t simm19 = (instr >> 5) & FIRST_19_BITS;
    address = (signExtend(simm19, 19) << 2) + state->registers[PC];
  }
  return address;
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
    return (int64_t)value;
  } else {
    return (int64_t)(value | mask);
  }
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