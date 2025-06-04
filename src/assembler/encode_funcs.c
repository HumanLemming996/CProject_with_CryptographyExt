#include <string.h>
#include "encode_funcs.h"

#include <stdio.h>
#include <stdlib.h>

#include "definitions.h"

uint32_t encode_DPArith(instruction_t *instr) {
    uint32_t encoding = 0;
    char *mns = instr->mnemonic;

    // encoding sf (32 or 64 bitness)
    encoding |= instr->operands[0].value.sf << 31;

    // encoding of opc
    int opc = 0;
    if (strcmp(mns, "add") == 0) {
        opc = 0;
    } else if (strcmp(mns, "adds") == 0 || strcmp(mns, "cmn") == 0) {
        opc = 1;
    } else if (strcmp(mns, "sub") == 0 || strcmp(mns, "neg") == 0) {
        opc = 2;
    } else if (strcmp(mns, "subs") == 0 || strcmp(mns, "cmp") == 0 || strcmp(mns, "negs") == 0) {
        opc = 3;
    } else {
        fprintf(stderr, "Unknown DP instruction");
        exit(EXIT_FAILURE);
    }
    encoding |= opc << 30;

    switch (instr->operands[instr->operand_count - 1].type) {
        case REGISTER: {

            int rd = 0;
            int rn = 0;
            int rm = 0;
            if (strncmp(instr->mnemonic, "add", 3) == 0) {
                rd = instr->operands[0].value.reg_num;
                rn = instr->operands[1].value.reg_num;
                rm = instr->operands[2].value.reg_num;
            }
        }
        case IMMEDIATE: {
            // so 0b100 in bits 28-26
            encoding |= 0x4 << 28;
            // arith so opi is 0b010 in bits 25-23
            encoding |= 0x2 << 25;

            int rd = 0;
            int rn = 0;
            int sh = 0;
            int imm = 0;

            if (strncmp(mns, "cm", 2) == 0) {
                rd = ZR;
                rn = instr->operands[0].value.reg_num;

            } else if (strncmp(mns, "neg", 3) == 0) {
                rd = instr->operands[0].value.reg_num;
                rn = ZR;
            } else if (strncmp(mns, "add", 3) == 0 || strncmp(mns, "sub", 3) == 0) {
                rd = instr->operands[0].value.reg_num;
                rn = instr->operands[1].value.reg_num;
            }
            sh = instr->operands[instr->operand_count - 1].value.shift.shift_type == LSL;
            imm = instr->operands[instr->operand_count - 1].value.imm;

            encoding |= rd;
            encoding |= rn << 9;
            encoding |= sh << 22;
            encoding |= imm << 21;
        }
        default: ;
    }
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