#ifndef UTILITY_FUNCS_H
#define UTILITY_FUNCS_H

int checkCond(state_t *state);
int64_t signExtend(uint64_t value, int bits);
void storeMem(uint8_t *mem, uint64_t address, int end, uint64_t value);
uint64_t loadReg(uint8_t *mem, uint64_t address, int end);
uint64_t addMode(state_t *state);
state_t *newState();
void freeMem(state_t *state);

#endif //UTILITY_FUNCS_H
