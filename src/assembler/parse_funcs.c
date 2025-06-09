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
        return  strtoll(str, NULL, 10);
    }
}

void parseOperand(char *operand_str, operand_t *operand) { //INCOMPLETE
    removeWhitespace(operand_str);

    if ((operand_str[0] == 'x' || operand_str[0] == 'w') && (isdigit(operand_str[1]) || operand_str[1] == 'z')) { // Register op
        operand->type = REGISTER;
        // Assume sf as 1 initially, if w reg then set to 0
        operand->value.reg_info.sf = 1;
        if (operand_str[0] == 'w') {
            operand->value.reg_info.sf = 0;
        }
        int reg_num = strtol(operand_str + 1, NULL, 10);
        if (operand_str[1] == 'z') {
            reg_num = 31;
        }
        if (reg_num < 0 || reg_num > 31) {
            fprintf(stderr, "Invalid register number");
        } else {
            operand->value.reg_info.reg_num = reg_num;
        }

    } else if (operand_str[0] == '#') { // Immediate op
        operand->type = IMMEDIATE;
        operand->value.imm = parseImmediate(operand_str + 1);
    } else if (operand_str[0] == '[') { //Memory op
        operand->type = MEMORY;
        char *exclam = strchr(operand_str, '!');
        char *end_bracket = strchr(operand_str, ']');
        *end_bracket = '\0';
        char *content = operand_str + 1;
        char *comma = strchr(content, ',');

        operand->value.memory.isPre = (exclam != NULL);
        if (comma) {
            *comma = '\0';
            removeWhitespace(content);
            int reg1_num = strtol(content + 1, NULL, 10);
            if (reg1_num < 0 || reg1_num > 30) {
                fprintf(stderr, "Invalid memory register");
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
                    fprintf(stderr, "Invalid memory register");
                }
                operand->value.memory.type = TWO_REGISTER;

            }
        } else {
            removeWhitespace(content);
            int reg_num = strtol(content+1, NULL, 10);
            if (reg_num < 0 || reg_num > 30) {
                fprintf(stderr, "Invalid memory register");
            }
            operand->value.memory.reg1 = reg_num;
            operand->value.memory.offset = 0;
            operand->value.memory.type = ONE_REGISTER;
        }
    } else if (strncmp(operand_str, "lsl", 3) == 0) { //LSL shift
        operand->type = SHIFT;
        char *shift_type = strtok(operand_str, " ");
        char *amount = strtok(NULL, " ");
        operand->value.shift.shift_type = LSL;
        if (amount[0] == '#') {
            if (strncmp(amount + 1, "0x", 2) == 0) {
                operand->value.shift.amount = strtol(amount + 1, NULL, 16);
            } else {
                operand->value.shift.amount = strtol(amount + 1, NULL, 10);
            }
        }
    } else if (strncmp(operand_str, "lsr", 3) == 0) { //LSL shift
        operand->type = SHIFT;
        char *shift_type = strtok(operand_str, " ");
        char *amount = strtok(NULL, " ");
        operand->value.shift.shift_type = LSR;
        if (amount[0] == '#') {
            if (strncmp(amount + 1, "0x", 2) == 0) {
                operand->value.shift.amount = strtol(amount + 1, NULL, 16);
            } else {
                operand->value.shift.amount = strtol(amount + 1, NULL, 10);
            }
        }
    } else if (strncmp(operand_str, "asr", 3) == 0) { //LSL shift
        operand->type = SHIFT;
        char *shift_type = strtok(operand_str, " ");
        char *amount = strtok(NULL, " ");
        operand->value.shift.shift_type = ASR;
        if (amount[0] == '#') {
            if (strncmp(amount + 1, "0x", 2) == 0) {
                operand->value.shift.amount = strtol(amount + 1, NULL, 16);
            } else {
                operand->value.shift.amount = strtol(amount + 1, NULL, 10);
            }
        }
    } else if (strncmp(operand_str, "ror", 3) == 0) { //LSL shift
        operand->type = SHIFT;
        char *shift_type = strtok(operand_str, " ");
        char *amount = strtok(NULL, " ");
        operand->value.shift.shift_type = ROR;
        if (amount[0] == '#') {
            if (strncmp(amount + 1, "0x", 2) == 0) {
                operand->value.shift.amount = strtol(amount + 1, NULL, 16);
            } else {
                operand->value.shift.amount = strtol(amount + 1, NULL, 10);
            }
        }
    } else { //Label op
        operand->type = LABEL;
        strcpy(operand->value.label, operand_str);
    }

}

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
    }
    char *operand = strtok(NULL, ",");
    while (operand != NULL) {
        removeWhitespace(operand);
        if (operand[0] == '[') {
            char *op2_str = strtok(NULL, ",");
            if (op2_str != NULL && strchr(op2_str, ']') != NULL) {
                char combined[128];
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