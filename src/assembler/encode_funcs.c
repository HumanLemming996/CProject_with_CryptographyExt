
#include "encode_funcs.h"
#include "definitions.h"

uint32_t encode_DP(instruction_t *instr) {
    uint32_t encoding = 0;
    return encoding;
}

uint32_t encode_SDT(instruction_t *instr) {
    uint32_t encoding = 0;
    return encoding;
}

uint32_t encode_Branch(instruction_t *instr) {
    uint32_t encoding = 0;
    return encoding;
}

uint32_t encode_Mul(instruction_t *instr) {
    uint32_t encoding = 0;
    return encoding;
}

uint32_t encode_WM(instruction_t *instr) {
    uint32_t encoding = 0;
    return encoding;
}

uint32_t encode(instruction_t *instr) {
    switch (instr->type) {
        case ARITHMETIC:
            return encode_DP(instr);
        case LOGICAL:
            return encode_DP(instr);
        case SDT:
            return encode_SDT(instr);
        case BRANCH:
            return encode_Branch(instr);
        case MULTIPLY:
            return encode_Mul(instr);
        case WIDE_MOVE:
            return encode_WM(instr);

        default:
            return 0x00000000;
    }
}