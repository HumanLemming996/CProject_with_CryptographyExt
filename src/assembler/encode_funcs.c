#include <string.h>
#include "encode_funcs.h"

#include <stdio.h>

#include "definitions.h"

uint32_t encode_DP(instruction_t *instr) {
    uint32_t encoding = 0;
    return encoding;
}

uint32_t getLabelAddress(char *labelName) {
	for (int i = 0; i < label_count; i++) {
		label_t label = labels[i];
		if (label.name == labelName) {
			return label.address;
		}
	}
	fprintf(stderr, "Error: Label not found\n");
	exit(EXIT_FAILURE);
}


uint32_t encode_SDT(instruction_t *instr) {
    uint32_t encoding = 0;
    operand_t ops[] = instr->operands;
    operand_t op1 = ops[0];
    operand_t op2 = ops[1];
    uint8_t sf = op1.value.reg_info.sf;
    uint8_t rt = op1.value.reg_info.reg_num;
	uint8_t L = (strcmp(instr->mnemonic, "ldr") == 0) ? 1 : 0;
	uint8_t isLdLit = (op2.type == LABEL || op2.type == IMMEDIATE) ? 1 : 0;
	uint8_t U = (op2.type == IMMEDIATE) ? 1 : 0;
	uint8_t xn = op2.value.memory.reg1;
	encoding |= rt;
	if (isLdLit) {
		// Logic for Load Literal
		if (op2.type == IMMEDIATE) {
			// Load literal with #N
			uint32_t simm19 = (((int32_t) (op2.value.imm - instr->address)) >> 2) & FIRST_19_BITS;
			// ------------------------------------------------- TODO
		} else {
			// Load literal with label
			char *labelName = op2.value.label;
			uint32_t address = getLabelAddress(labelName);
			uint32_t simm19 = (((int32_t)(address - instr->address)) >> 2) & FIRST_19_BITS;

			// ------------------------------------------------- TODO
		}
		encoding |= simm19 << 5; // add simm19
		encoding |= 0x18 << 19; // add bit pattern for load lit
		encoding |= ((uint32_t) sf) << 30; // add sf
		return encoding;
	}
	switch (op2.value.memory.type) {
		case ONE_REGISTER:
			// Logic for Post indexed
			// ------------------------------------------------- TODO
			break;
		case TWO_REGISTER:
			// Reg offset
			uint8_t xm = op2.value.memory.reg2;
			// ------------------------------------------------- TODO
			break;
		case REG_IMM:
			// Unsigned and Preindexed
			int64_t simm = op2.value.memory.offset;
			int8_t shift = sf ? 8 : 4;
			uint64_t imm = ((uint64_t) simm) >> shift; // imm12
			uint64_t imm12 = imm & 0xfff;
			uint16_t simm9 = ((uint64_t) simm) && 0x1ff; // -5 from 10b to 5b signed is 1111111011 to 11011 need to truncate the bits
			if (op2.value.memory.isPre) {
				// pre index logic
				// ------------------------------------------------- TODO
			} else {
				// Unsigned logic
				// ------------------------------------------------- TODO
			}
			break;
	}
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

        default:
            return 0x00000000;
    }
}