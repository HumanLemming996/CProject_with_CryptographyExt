#include "parse_funcs.h"

#include <ctype.h>

#include "definitions.h"
#include "utility_funcs.h"
#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>

int64_t parseImmediate(char *str) {
    if (strncmp(str, "0x", 2) == 0) {
        return strtoll(str, NULL, 16);
    } else {
        return strtoll(str, NULL, 10);
    }
}

void parseShift(char *operand_str, operand_t *operand, shift_t type) {
    operand->type = SHIFT;
    strtok(operand_str, " ");
    char *amount = strtok(NULL, " ");
    operand->value.shift.shift_type = type;
    if (amount[0] == '#') {
        operand->value.shift.amount = parseImmediate(amount+1);
    }
}
/*
 * Takes in an operand string and will figure out what type of operand it is
 * and save all relevant information from string into operand struct provided
 */
void parseOperand(char *operand_str, operand_t *operand) {
    removeWhitespace(operand_str);

    if ((operand_str[0] == 'x' || operand_str[0] == 'w') && (isdigit(operand_str[1]) || operand_str[1] == 'z')) { // Register op
        operand->type = REGISTER;

        // Set sf
        if (operand_str[0] == 'w') {
            operand->value.reg_info.sf = 0;
        } else {
            operand->value.reg_info.sf = 1;
        }

        // Extract register number
        int reg_num;
        if (operand_str[1] == 'z') {
            reg_num = 31;
        } else {
            reg_num = strtol(operand_str + 1, NULL, 10);
        }
        if (reg_num < 0 || reg_num > 31) {
            fprintf(stderr, "Invalid register number\n");
        } else {
            operand->value.reg_info.reg_num = reg_num;
        }

    } else if (operand_str[0] == '#') { // Immediate operand
        operand->type = IMMEDIATE;
        operand->value.imm = parseImmediate(operand_str + 1);
    } else if (operand_str[0] == '[') { // Memory operand
        operand->type = MEMORY;
        char *exclam = strchr(operand_str, '!');

        char *end_bracket = strchr(operand_str, ']');
        *end_bracket = '\0';

        char *content = operand_str + 1;
        char *comma = strchr(content, ',');

        operand->value.memory.isPre = (exclam != NULL);

        // If there is a comma then we know that there is additional register or immediate value to be parsed
        if (comma) {
            *comma = '\0';
            removeWhitespace(content);
            int reg1_num = strtol(content + 1, NULL, 10);
            if (reg1_num < 0 || reg1_num > 30) {
                fprintf(stderr, "Invalid memory register\n");
            }
            operand->value.memory.reg1 = reg1_num;

            char *arg2_str = comma + 1;
            removeWhitespace(arg2_str);
            // Handles case where 2nd arg is offset
            if (arg2_str[0] == '#') {
                operand->value.memory.offset = parseImmediate(arg2_str + 1);
                operand->value.memory.type = REG_IMM;
            } else {  // Handles case where 2nd arg is known to be reg
                int reg2_num = strtol(arg2_str + 1, NULL, 10);
                operand->value.memory.reg2 = reg2_num;
                if (reg2_num < 0 || reg2_num > 30) {
                    fprintf(stderr, "Invalid memory register\n");
                }
                operand->value.memory.type = TWO_REGISTER;
            }
        } else {
            removeWhitespace(content);
            int reg_num = strtol(content+1, NULL, 10);
            if (reg_num < 0 || reg_num > 30) {
                fprintf(stderr, "Invalid memory register\n");
            }
            operand->value.memory.reg1 = reg_num;
            operand->value.memory.offset = 0;
            operand->value.memory.type = ONE_REGISTER;
        }
    } else if (strncmp(operand_str, "lsl", 3) == 0) { //LSL shift
        parseShift(operand_str, operand, LSL);

    } else if (strncmp(operand_str, "lsr", 3) == 0) { //LSR shift
        parseShift(operand_str, operand, LSR);

    } else if (strncmp(operand_str, "asr", 3) == 0) { //ASR shift
        parseShift(operand_str, operand, ASR);

    } else if (strncmp(operand_str, "ror", 3) == 0) { //ROR shift
        parseShift(operand_str, operand, ROR);

    } else { //Label operand
        operand->type = LABEL;
        strcpy(operand->value.label, operand_str);
    }

}

/*
 * Extracts the instruction mnemonic and all associated operands which is saved in instruction struct
 */
void parseInstruction(char *line, instruction_t *instr) {
    char line_copy[MAX_LINE_LEN];
    strcpy(line_copy, line);

    char *token = strtok(line_copy, " ");

    strcpy(instr->mnemonic, token);
    instr->type = decodeGroup(token);
    instr->operand_count = 0;

    if (instr->type == DIRECTIVE) {
        char *value_str = strtok(NULL, " ");
        operand_t operand;
        operand.type = IMMEDIATE;
        operand.value.imm = parseImmediate(value_str);
        instr->operands[0] = operand;
        return;
    }

    char *operand = strtok(NULL, ",");
    while (operand != NULL) {
        removeWhitespace(operand);
        if (operand[0] == '[') {
            // Since we are tokenising on commas we need to recombine any operands of the form [op1, op2]
            char *op2_str = strtok(NULL, ",");
            if (op2_str != NULL && strchr(op2_str, ']') != NULL) {
                char combined[128];
                combined[0] = '\0';
                strcat(combined, operand);
                strcat(combined, ",");
                strcat(combined, op2_str);
                parseOperand(combined, &instr->operands[instr->operand_count]);
                instr->operand_count++;
                operand = strtok(NULL, ",");
            } else {
                parseOperand(operand, &instr->operands[instr->operand_count]);
                instr->operand_count++;
                if (op2_str != NULL) {
                    parseOperand(op2_str, &instr->operands[instr->operand_count]);
                    instr->operand_count++;
                }
                operand = strtok(NULL, ",");
            }
        } else {
            parseOperand(operand, &instr->operands[instr->operand_count]);
            instr->operand_count++;
            operand = strtok(NULL, ",");
        }
    }
}