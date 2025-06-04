#include <string.h>
#include "encode_funcs.h"

#include <stdio.h>
#include <stdlib.h>

#include "definitions.h"
#include "utility_funcs.h"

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
        encoding |= 0x14000000; //encode bits 26-21
        //encode simm26
        if (instr->operand_count >= 1 && instr->operands[0].type == IMMEDIATE) {
            uint32_t offset = instr->operands[0].value.imm / 4;
            encoding |= (offset & 0x03ffffff);
        } else if (instr->operand_count >= 1 && instr->operands[0].type == LABEL) {
            label_t label = labels[findLabel(instr->operands[0].value.label)];
            uint32_t offset = label.address - instr->address;
            encoding |= (offset & 0x03ffffff);
        } else {
            fprintf(stderr, "Expected literal value for 'b' instruction");
        }
    } else if (strcmp(instr->mnemonic, "br") == 0) {
        encoding |= 0xd61F0000; // encode bits 10-31
        //encode xn
        if (instr->operand_count >= 1 && instr->operands[0].type == REGISTER) {
            encoding |= instr->operands[0].value.reg_num << 5;
        } else {
            fprintf(stderr, "Expected register for 'br' instruction");
        }
    } else if (strncmp(instr->mnemonic, "b.", 2) == 0){
        encoding |= 0x54000000; //encode bits 24-31
        char *cond = instr->mnemonic + 2;
        //encode condition bits 0-3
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
            fprintf(stderr, "Unknown branch condition");
        }
        //encode simm19
        if (instr->operand_count >= 1 && instr->operands[0].type == IMMEDIATE) {
            uint32_t offset = instr->operands[0].value.imm / 4;
            encoding |= (offset & 0x0007ffff) << 5;
        } else if (instr->operand_count >= 1 && instr->operands[0].type == LABEL) {
            label_t label = labels[findLabel(instr->operands[0].value.label)];
            uint32_t offset = label.address - instr->address;
            encoding |= (offset & 0x0007ffff) << 5;
        } else {
            fprintf(stderr, "Expected literal value for 'b.' instruction");
        }
    } else {
        fprintf(stderr, "Unknown branch instruction");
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
        // case SHIFT_LSL:
        //     // ENCODE
        // case SHIFT_LSR:
        //     // ENCODE
        // case SHIFT_ASR:
        //     // ENCODE
        // case SHIFT_ROR:
        //     // ENCODE


        default:
            return 0x00000000;
    }
}