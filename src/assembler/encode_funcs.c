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
    // 00011011000000000000000000000000
    encoding |= 0x1B000000;

    if (instr->operands[0].type == REGISTER) {
        int sf = instr->operands[0].value.sf;
        encoding |= sf << 31;
    } else {
        fprintf(stderr, "Register operand missing for move instruction");
    }

    if (strcmp(instr->mnemonic, "madd") == 0) {
        encoding |= 0x0 << 15;
        encoding |= (instr->operands[3].value.reg_num & 0x1F) << 10;
    } else if (strcmp(instr->mnemonic, "msub") == 0) {
        encoding |= 0x1 << 15;
        encoding |= (instr->operands[3].value.reg_num & 0x1F) << 10;
    } else if (strcmp(instr->mnemonic, "mul") == 0) {
        encoding |= 0x0 << 15;
        encoding |= (0x1F) << 10;
    } else if (strcmp(instr->mnemonic, "mneg") == 0) {
        encoding |= 0x1 << 15;
        encoding |= (0x1F) << 10;
    } else {
        fprintf(stderr, "Unknown move instruction");
    }

    if (instr->operand_count >= 3 && instr->operands[0].type == REGISTER
        && instr->operands[1].type == REGISTER
        && instr->operands[2].type == REGISTER) {
        encoding |= (instr->operands[2].value.reg_num & 0x1F) << 16;
        encoding |= (instr->operands[1].value.reg_num & 0x1F) << 5;
        encoding |= (instr->operands[0].value.reg_num & 0x1F);
    } else {
        fprintf(stderr, "Register operand missing for move instruction");
    }

    return encoding;
}

uint32_t encode_WM(instruction_t *instr) {
    uint32_t encoding = 0;
    //100101
    encoding |= 0x12800000;
    int is32bit = 0;

    if (instr->operands[0].type == REGISTER) {
        int sf = instr->operands[0].value.sf;
        encoding |= sf << 31;
        is32bit = sf == 0;
    } else {
        fprintf(stderr, "Register operand missing for move instruction");
    }

    if (strcmp(instr->mnemonic, "movn") == 0) {
        encoding |= 0x0 << 29; // op = 00 for movn
    } else if (strcmp(instr->mnemonic, "movz") == 0) {
        encoding |= 0x2 << 29; // op = 10 for movz
    } else if (strcmp(instr->mnemonic, "movk") == 0) {
        encoding |= 0x3 << 29; // op = 11 for movk
    } else {
        fprintf(stderr, "Unknown move instruction");
    }

    if (instr->operand_count >= 1 && instr->operands[0].type == REGISTER) {
        encoding |= instr->operands[0].value.reg_num & 0x1F;
    } else {
        fprintf(stderr, "Register operand missing for move instruction");
    }

    if (instr->operand_count >= 2 && instr->operands[1].type == IMMEDIATE) {
        const uint16_t imm16 = instr->operands[1].value.imm & 0xFFFF;
        encoding |= imm16 << 5;
    } else {
        fprintf(stderr, "Immediate operand missing for move instruction");
    }

    if (instr->operand_count >= 3 && instr->operands[2].type == SHIFT) {
        const int hw = instr->operands[3].value.shift.amount / 16;
        if (is32bit && hw < 2) {
            encoding |= hw << 22;
        } else if (!is32bit && hw < 4) {
            encoding |= hw << 22;
        } else {
            fprintf(stderr, "Shift amount too large for move instruction");
        }
    } else {
        fprintf(stderr, "Shift operand missing for move instruction");
    }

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