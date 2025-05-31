#include <stdlib.h>
#include <stdint.h>
#include <stdio.h>
#include "definitions.h"
#include "utility_funcs.h"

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
// storeMem takes in memory pointer, the value from reg, an address and sf.
// Then based on sf determine number of memory spaces for the value to be stored
void storeMem(uint8_t *mem, uint64_t address, int end, uint64_t value) {
  // Error if the final address that will be accessed, mem[address+end] is out of bounds. Exit func.
  // Comment out for debugging ///////////
  if (address + end > MEMORY_SIZE) {
    fprintf(stderr, "Out of mem\n");
    exit(EXIT_FAILURE);
  }
  ////////////////////////////////////////
  // Put LSB in mem[address]
  fprintf(stderr, "Storing at address: %lx\n", address);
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
  fprintf(stderr, "mem[0x4] %x\n", mem[0x4]);
  fprintf(stderr, "mem[0x5] %x\n", mem[0x5]);
  fprintf(stderr, "mem[0x6] %x\n", mem[0x6]);
  fprintf(stderr, "mem[0x7] %x\n", mem[0x7]);
  fprintf(stderr, "mem[0x8] %x\n", mem[0x8]);
  fprintf(stderr, "mem[0x9] %x\n", mem[0x9]);
  fprintf(stderr, "mem[0xa] %x\n", mem[0xa]);
  fprintf(stderr, "mem[0xb] %x\n", mem[0xb]);
  for (int i = 0; i<end; i++) {
    // In each loop shift by 8b to left and add the bits in the mem location to value
    value |= ((uint64_t)(mem[address + i])) << (8*i);
	fprintf(stderr, "Loading at address: %lx\n", address + i);
	fprintf(stderr, "Value: %lx\n", value);
	fprintf(stderr, "mem[%lx] = %02x\n", address + i, mem[address + i]);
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
  fprintf(stderr, "Instruction: %x\n", instr);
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
	fprintf(stderr, "simm19: %lx\n", simm19);
    address = (signExtend(simm19, 19) << 2) + regs[PC] - 4;
  }
  return address;
}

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