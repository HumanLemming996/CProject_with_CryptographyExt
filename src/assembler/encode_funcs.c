#include <string.h>
#include "encode_funcs.h"

#include <stdio.h>
#include <stdlib.h>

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
    if (strcmp(instr->mnemonic, "b") == 0) {
        encoding |= 0x14000000;
    } else if (strcmp(instr->mnemonic, "br") == 0) {
        encoding |= 0xd6000000;
    } else if (strncmp(instr->mnemonic, "b.", 2) == 0){
        encoding |= 0x54000000;
        char *cond = instr->mnemonic + 2;
        if (strncmp(cond, "eq", 2) == 0) {
            encoding |= 0x0;
        } else if (strncmp(cond, "ne", 2) == 0) {
            encoding |= 0x1;
        } else if (strncmp(cond, "ge", 2) == 0) {
            encoding |= 0xa;
        } else if (strncmp(cond, "lt", 2) == 0) {
            encoding |= 0xb;
        } else if (strncmp(cond, "gt", 2) == 0) {
            encoding |= 0xc;
        } else if (strncmp(cond, "le", 2) == 0) {
            encoding |= 0xd;
        } else if (strncmp(cond, "al", 2) == 0) {
            encoding |= 0xe;
        } else {
            fprintf(stderr, "Unkown branch condition");
        }
    } else {
        fprintf(stderr, "Unknown branch instruction");
    }
    //Might need to move this as encodings will have different shift values depending on branch type
    if (instr->operand_count >= 1 && instr->operands[0].type == IMMEDIATE) {
        // add encoding
    } else if (instr->operand_count >= 1 && instr->operands[0].type == REGISTER) {
        // add encoding
    }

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
        case SHIFT_LSL:
            // ENCODE
        case SHIFT_LSR:
            // ENCODE
        case SHIFT_ASR:
            // ENCODE
        case SHIFT_ROR:
            // ENCODE


        default:
            return 0x00000000;
    }
}