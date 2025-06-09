#include <string.h>
#include "encode_funcs.h"

#include <stdio.h>
#include <stdlib.h>

#include "definitions.h"
#include "utility_funcs.h"

uint32_t encode_DPArith(instruction_t *instr) {
    uint32_t encoding = 0;
    char *mns = instr->mnemonic;

    // encoding sf (32 or 64 bitness)
    encoding |= instr->operands[0].value.reg_info.sf << 31;

    // encoding of opc
    int opc = 0;
    if (strcmp(mns, "add") == 0) {
        opc = 0x0;
    } else if (strcmp(mns, "adds") == 0 || strcmp(mns, "cmn") == 0) {
        opc = 0x1;
    } else if (strcmp(mns, "sub") == 0 || strcmp(mns, "neg") == 0) {
        opc = 0x2;
    } else if (strcmp(mns, "subs") == 0 || strcmp(mns, "cmp") == 0 || strcmp(mns, "negs") == 0) {
        opc = 0x3;
    } else {
        fprintf(stderr, "Unknown DP instruction");
        exit(EXIT_FAILURE);
    }
    encoding |= opc << 29;

    int i_type = 0;
    if (instr->operands[instr->operand_count - 1].type == SHIFT) {
        i_type = instr->operand_count - 2;
    } else {
        i_type = instr->operand_count - 1;
    }

    switch (instr->operands[i_type].type) {
        case REGISTER: {
            // so 0b0101 in bits 28-25
            encoding |= 0x5 << 25;

            int rd = 0;
            int rn = 0;
            int rm = 0;
            int opr = 0;
            int operand = 0;


            if (instr->operands[instr->operand_count - 1].type == SHIFT) {
                // setting opr for each shift
                switch (instr->operands[instr->operand_count - 1].value.shift.shift_type) {
                    case LSL:
                        opr = 0x8;
                        break;

                    case LSR:
                        opr = 0xA;
                        break;

                    case ASR:
                        opr = 0xC;
                        break;

                    default: {
                        fprintf(stderr, "unknown shift type");
                        exit(EXIT_FAILURE);
                    }
                }
            }

            if (strncmp(mns, "cm", 2) == 0) {
                rd = ZR;
                rn = instr->operands[0].value.reg_info.reg_num;
            } else if (strncmp(mns, "neg", 3) == 0) {
                rd = instr->operands[0].value.reg_info.reg_num;
                rn = ZR;
            } else if (strncmp(mns, "add", 3) == 0 || strncmp(mns, "sub", 3) == 0) {
                rd = instr->operands[0].value.reg_info.reg_num;
                rn = instr->operands[1].value.reg_info.reg_num;
            } else {
                fprintf(stderr, "Unknown DP Instruction");
                exit(EXIT_FAILURE);
            }

            if (instr->operands[instr->operand_count - 1].type == SHIFT) {
                rm = instr->operands[instr->operand_count - 2].value.reg_info.reg_num;
                operand = instr->operands[instr->operand_count - 1].value.shift.amount;
            } else {
                opr = 0x8;
                operand = 0;
                rm = instr->operands[instr->operand_count - 1].value.reg_info.reg_num;
            }

            encoding |= rd;
            encoding |= rn << 5;
            encoding |= operand << 10;
            encoding |= rm << 16;
            encoding |= opr << 21;

            break;
        }
        case IMMEDIATE: {
            // so 0b100 in bits 28-26
            encoding |= 0x4 << 26;
            // arith so opi is 0b010 in bits 25-23
            encoding |= 0x2 << 23;

            int rd = 0;
            int rn = 0;
            int sh = 0;
            int imm = 0;

            if (strncmp(mns, "cm", 2) == 0) {
                rd = ZR;
                rn = instr->operands[0].value.reg_info.reg_num;
            } else if (strncmp(mns, "neg", 3) == 0) {
                rd = instr->operands[0].value.reg_info.reg_num;
                rn = ZR;
            } else if (strncmp(mns, "add", 3) == 0 || strncmp(mns, "sub", 3) == 0) {
                rd = instr->operands[0].value.reg_info.reg_num;
                rn = instr->operands[1].value.reg_info.reg_num;
            } else {
                fprintf(stderr, "Unknown DP Instruction");
                exit(EXIT_FAILURE);
            }
            if (instr->operands[instr->operand_count -1].type == SHIFT) {
                if (instr->operands[instr->operand_count - 1].value.shift.amount == 0) {
                    sh = 0;
                    imm = instr->operands[instr->operand_count - 2].value.imm;
                } else if (instr->operands[instr->operand_count - 1].value.shift.amount == 12) {
                    sh = 1;
                    imm = instr->operands[instr->operand_count - 2].value.imm;
                } else {
                    // fprintf(stderr, "immediate shift can only be 0 or 12");
                    // exit(EXIT_FAILURE);
                    sh = 0;
                    imm = instr->operands[instr->operand_count - 1].value.imm;
                }
            } else {
                sh = 0;
                imm = instr->operands[instr->operand_count - 1].value.imm;
            }

            encoding |= rd;
            encoding |= rn << 5;
            encoding |= sh << 22;
            encoding |= imm << 10;

            break;
        }
        default:
            fprintf(stderr, "Unknown DP");
            exit(EXIT_FAILURE);
    }
    return encoding;
}

uint32_t encode_DPLogical(instruction_t *instr) {
    uint32_t encoding = 0;
    char *mns = instr->mnemonic;

    // encoding sf (32 or 64 bitness)
    encoding |= instr->operands[0].value.reg_info.sf << 31;

    // bits 28-25 are 0b0101
    encoding |= 0x5 << 25;

    int rd = 0;
    int rn = 0;
    int rm = 0;
    int operand = 0;
    int shift = 0;

    if (strcmp(mns, "tst") == 0) {
        rd = ZR;
        rn = instr->operands[0].value.reg_info.reg_num;
    } else if (strcmp(mns, "mvn") == 0 || strcmp(mns, "mov") == 0) {
        rd = instr->operands[0].value.reg_info.reg_num;
        rn = ZR;
    } else {
        rd = instr->operands[0].value.reg_info.reg_num;
        rn = instr->operands[1].value.reg_info.reg_num;
    }

    if (instr->operands[instr->operand_count - 1].type == REGISTER) {
        rm = instr->operands[instr->operand_count - 1].value.reg_info.reg_num;
        operand = 0;
        shift = LSL;
    } else {
        rm = instr->operands[instr->operand_count - 2].value.reg_info.reg_num;
        operand = instr->operands[instr->operand_count - 1].value.shift.amount;
        shift = instr->operands[instr->operand_count - 1].value.shift.shift_type;
    }

    encoding |= rd;
    encoding |= rn << 5;
    encoding |= rm << 16;
    encoding |= operand << 10;
    encoding |= shift << 22;

    if (strcmp(mns, "and") == 0) {
        // setting opc, then N
        encoding |= 0x0 << 29;
        encoding |= 0x0 << 21;
    } else if (strcmp(mns, "bic") == 0) {
        encoding |= 0x0 << 29;
        encoding |= 0x1 << 21;
    } else if (strcmp(mns, "orr") == 0 || strcmp(mns, "mov") == 0) {
        encoding |= 0x1 << 29;
        encoding |= 0x0 << 21;
    } else if (strcmp(mns, "orn") == 0 || strcmp(mns, "mvn") == 0) {
        encoding |= 0x1 << 29;
        encoding |= 0x1 << 21;
    } else if (strcmp(mns, "eor") == 0) {
        encoding |= 0x2 << 29;
        encoding |= 0x0 << 21;
    } else if (strcmp(mns, "eon") == 0) {
        encoding |= 0x2 << 29;
        encoding |= 0x1 << 21;
    } else if (strcmp(mns, "ands") == 0 || strcmp(mns, "tst") == 0) {
        encoding |= 0x3 << 29;
        encoding |= 0x0 << 21;
    } else if (strcmp(mns, "bics") == 0) {
        encoding |= 0x3 << 29;
        encoding |= 0x1 << 21;
    }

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
    uint8_t sf = instr->operands[0].value.reg_info.sf;
    uint8_t rt = instr->operands[0].value.reg_info.reg_num;
	uint8_t L = (strcmp(instr->mnemonic, "ldr") == 0) ? 1 : 0;
	uint8_t isLdLit = (instr->operands[1].type == LABEL || instr->operands[1].type == IMMEDIATE) ? 1 : 0;
	encoding |= rt;
	encoding |= ((uint32_t) sf) << 30; // add sf
	if (instr->operand_count <= 1 || instr->operand_count > 3) {
		fprintf(stderr, "SDT Error: Operand count must be greater than 1 and less than 4\n");
		exit(EXIT_FAILURE);
	}

	if (isLdLit) {
		// Logic for Load Literal
		int64_t offset;
		if (instr->operands[1].type == IMMEDIATE) {
			// Load literal with #N
			offset = (int64_t)instr->operands[1].value.imm - (int64_t)instr->address;
		} else {
			// Load literal with label
			char *labelName = instr->operands[1].value.label;
			uint32_t address = getLabelAddress(labelName);
			offset = (int64_t)address - (int64_t)instr->address;
		}
		uint32_t simm19 = (offset >> 2) & FIRST_19_BITS;
		encoding |= simm19 << 5; // add simm19
		encoding |= 0x18 << 24; // add bit pattern for load lit
		return encoding;
	}

	// 32nd bit must be 1
	encoding |= 0x80000000;
	// all have bits 11100 after sf
	encoding |= 0x1c << 25;
	uint8_t xn = instr->operands[1].value.memory.reg1;
	encoding |= ((uint32_t) xn) << 5;
	encoding |= ((uint32_t) L) << 22;
    int U = 0;

	switch (instr->operands[1].value.memory.type) {
		case ONE_REGISTER: {
			// Logic for Post indexed
			operand_t op3 = ops[2];
		    int64_t simm;
		    if (instr->operand_count == 2 && !instr->operands[1].value.memory.isPre) {
		        encoding |= 0x1 << 24;
		        U = 1;
		    }
		    if (instr->operand_count >= 3) {
		        simm = instr->operands[2].value.imm;
		    } else {
		        simm = 0;
		    }
			uint32_t simm9 = ((uint64_t) simm) & 0x1ff;
		    if (!U) {
			    encoding |= 0x1 << 10;
		    }
			encoding |= simm9 << 12;
			break;
		}
		case TWO_REGISTER: {
			// Reg offset
			uint8_t xm = instr->operands[1].value.memory.reg2;
			encoding |= 0x1a << 10;
			encoding |= ((uint32_t) xm) << 16;
			encoding |= 0x1 << 21;
			break;
		}
		case REG_IMM: {
			// Unsigned and Pre-indexed
			int64_t simm = instr->operands[1].value.memory.offset;
			int8_t shift = sf ? 3 : 2;
			uint64_t imm = ((uint64_t) simm) >> shift;
			uint64_t imm12 = imm & 0xfff;
			uint32_t simm9 = ((uint64_t) simm) & 0x1ff;
			if (instr->operands[1].value.memory.isPre) {
				// pre index logic
				encoding |= 0x3 << 10;
				encoding |= simm9 << 12;
			} else {
				// Unsigned logic
				encoding |= imm12 << 10;
				//encoding |= 0x1 << 24;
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
            encoding |= (offset & FIRST_26_BITS);
        } else if (instr->operand_count >= 1 && instr->operands[0].type == LABEL) {
            label_t label = labels[findLabel(instr->operands[0].value.label)];
            int32_t offset = ((int32_t) label.address - (int32_t) instr->address) / 4;
            encoding |= (offset & FIRST_26_BITS);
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
            encoding |= (offset & FIRST_19_BITS) << 5;
        } else if (instr->operand_count >= 1 && instr->operands[0].type == LABEL) {
            label_t label = labels[findLabel(instr->operands[0].value.label)];
            int32_t offset = ((int32_t) label.address - (int32_t) instr->address) / 4;
            encoding |= (offset & FIRST_19_BITS) << 5;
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
    // 00011011000000000000000000000000
    encoding |= 0x1B000000;

    if (instr->operands[0].type == REGISTER) {
        int sf = instr->operands[0].value.reg_info.sf;
        encoding |= sf << 31;
    } else {
        fprintf(stderr, "Register operand missing for move instruction");
    }

    if (strcmp(instr->mnemonic, "madd") == 0) {
        encoding |= 0x0 << 15;
        encoding |= (instr->operands[3].value.reg_info.reg_num & 0x1F) << 10;
    } else if (strcmp(instr->mnemonic, "msub") == 0) {
        encoding |= 0x1 << 15;
        encoding |= (instr->operands[3].value.reg_info.reg_num & 0x1F) << 10;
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
        encoding |= (instr->operands[2].value.reg_info.reg_num & 0x1F) << 16;
        encoding |= (instr->operands[1].value.reg_info.reg_num & 0x1F) << 5;
        encoding |= (instr->operands[0].value.reg_info.reg_num & 0x1F);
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
        int sf = instr->operands[0].value.reg_info.sf;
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
        encoding |= instr->operands[0].value.reg_info.reg_num & 0x1F;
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
        const int hw = instr->operands[2].value.shift.amount / 16;
        if (is32bit && hw < 2) {
            encoding |= hw << 21;
        } else if (!is32bit && hw < 4) {
            encoding |= hw << 21;
        } else {
            fprintf(stderr, "Shift amount too large for move instruction");
        }
    }
    // else {
    //     fprintf(stderr, "Shift operand missing for move instruction");
    // }

    return encoding;
}

uint32_t encode_Directive(instruction_t *instr) {
    return instr->operands[0].value.imm;
}

uint32_t encode(instruction_t *instr) {
    switch (instr->type) {
        case ARITHMETIC:
            return encode_DPArith(instr);
        case LOGICAL:
            return encode_DPLogical(instr);
        case SDT:
            return encode_SDT(instr);
        case BRANCH:
            return encode_Branch(instr);
        case MULTIPLY:
            return encode_Mul(instr);
        case WIDE_MOVE:
            return encode_WM(instr);
        case DIRECTIVE:
            return instr->operands[0].value.imm;
        default:
            return 0x00000000;

        uint32_t (*encodeFuncs[7]) (instruction_t*) = {encode_DPArith, encode_DPLogical, encode_WM, encode_Mul,
                                                        encode_Branch, encode_SDT, encode_Directive};
        return encodeFuncs[instr->type](instr);
    }
}