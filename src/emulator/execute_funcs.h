//
// Created by Gagan Gnawali on 29/05/2025.
//

#ifndef EXECUTE_FUNCS_H
#define EXECUTE_FUNCS_H

void executeBranch(state_t *state);
void executeDPIImmArith(state_t *state, int r_width, const uint64_t mask);
void executeDPIImmWideMove(state_t *state, int r_width, const uint64_t mask);
void executeDPIImm(state_t *state);
void executeDPIReg(state_t *state);
void execSDT(state_t *state);


#endif //EXECUTE_FUNCS_H
