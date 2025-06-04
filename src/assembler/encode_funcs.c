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

uint32_t getLabelAddress(char *labelName) {
	for (int i = 0; i < label_count; i++) {
		label_t label = labels[i];
		if (strcmp(label.name, labelName) == 0) {
			return label.address;
		}
	}
	fprintf(stderr, "Error: Label not found\n");
	exit(EXIT_FAILURE);
}


uint32_t encode_SDT(instruction_t *instr) {
    uint32_t encoding = 0;
    operand_t *ops = instr->operands;
    operand_t op1 = ops[0];
    operand_t op2 = ops[1];
    uint8_t sf = op1.value.reg_info.sf;
    uint8_t rt = op1.value.reg_info.reg_num;
	uint8_t L = (strcmp(instr->mnemonic, "ldr") == 0) ? 1 : 0;
	uint8_t isLdLit = (op2.type == LABEL || op2.type == IMMEDIATE) ? 1 : 0;
	encoding |= rt;
	encoding |= ((uint32_t) sf) << 30; // add sf
	if (instr->operand_count <= 1 || instr->operand_count > 3) {
		fprintf(stderr, "SDT Error: Operand count must be greater than 1 and less than 4\n");
		exit(EXIT_FAILURE);
	}

	if (isLdLit) {
		// Logic for Load Literal
		int64_t offset;
		if (op2.type == IMMEDIATE) {
			// Load literal with #N
			offset = (int64_t)op2.value.imm - (int64_t)instr->address;
		} else {
			// Load literal with label
			char *labelName = op2.value.label;
			uint32_t address = getLabelAddress(labelName);
			offset = (int64_t)address - (int64_t)instr->address;
		}
		uint32_t simm19 = (offset >> 2) & FIRST_19_BITS;
		encoding |= simm19 << 5; // add simm19
		encoding |= 0x18 << 19; // add bit pattern for load lit
		return encoding;
	}
	// 32nd bit must be 1
	encoding |= 0x80000000;
	// all have bits 11100 after sf
	encoding |= 0x1c << 25;
	uint8_t xn = op2.value.memory.reg1;
	encoding |= ((uint32_t) xn) << 5;
	encoding |= ((uint32_t) L) << 22;
	switch (op2.value.memory.type) {
		case ONE_REGISTER: {
			// Logic for Post indexed
			operand_t op3 = ops[2];
			int64_t simm = op3.value.imm;
			uint32_t simm9 = ((uint64_t) simm) & 0x1ff;
			encoding |= 0x1 << 10;
			encoding |= simm9 << 12;
			break;
		}
		case TWO_REGISTER: {
			// Reg offset
			uint8_t xm = op2.value.memory.reg2;
			encoding |= 0x1a << 10;
			encoding |= ((uint32_t) xm) << 16;
			encoding |= 0x1 << 21;
			break;
		}
		case REG_IMM: {
			// Unsigned and Preindexed
			int64_t simm = op2.value.memory.offset;
			int8_t shift = sf ? 3 : 2;
			uint64_t imm = ((uint64_t) simm) >> shift; // imm12
			uint64_t imm12 = imm & 0xfff;
			uint32_t simm9 = ((uint64_t) simm) & 0x1ff;
			if (op2.value.memory.isPre) {
				// pre index logic
				encoding |= 0x3 << 10;
				encoding |= simm9 << 12;
			} else {
				// Unsigned logic
				encoding |= imm12 << 10;
				encoding |= 0x1 << 24;
			}
			break;
		}
	}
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
            encoding |= instr->operands[0].value.reg_info.reg_num << 5;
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