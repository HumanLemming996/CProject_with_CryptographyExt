#ifndef EXECUTE_FUNCS_H
#define EXECUTE_FUNCS_H

void executeBranch(state_t *state);
void setCondFlagsDPI(state_t *state, uint64_t res,  uint64_t op2, uint64_t carry, uint64_t rn_value, int r_width);
void executeDPIImmArith(state_t *state, int r_width, const uint64_t mask);
void executeDPIImmWideMove(state_t *state, int r_width, const uint64_t mask);
void executeDPIImm(state_t *state);
void executeDPIReg(state_t *state);
void execSDT(state_t *state);


#endif //EXECUTE_FUNCS_H
