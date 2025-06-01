#include "parse_funcs.h"
#include "definitions.h"
#include "utility_funcs.h"
#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>

void parseOperand(char *operand_str, operand_t *operand) { //INCOMPLETE
    removeWhitespace(operand_str);

    if (operand_str[0] == 'x' || operand_str[0] == 'w' || operand_str[0] == 'r') {
        operand->type = REGISTER;
        int reg_num = strtol(operand_str + 1, NULL, 10);
        if (reg_num < 0 || reg_num > 30) {
            fprintf(stderr, "Invalid register number");
        } else {
            operand->value.reg_num = reg_num;
        }
    } else if (operand_str[0] == '#') {
        operand->type = IMMEDIATE;
        if (strncmp(operand_str + 1, "0x", 2) == 0) {
            operand->value.imm = (int64_t) strtoll(operand_str+1, NULL, 16);
        } else {
            operand->value.imm = (int64_t) strtoll(operand_str + 1, NULL, 10);
        }
    } else if (operand_str[0] == '[') {
        //MEMORY operand
    }

}

void parseInstruction(char *line, instruction_t *instr) {
    char line_copy[MAX_LINE_LEN];
    strcpy(line_copy, line);

    char *token = strtok(line_copy, " ");

    strcpy(instr->mnemonic, token);
    instr->type = decodeGroup(token);
    instr->operand_count = 0;


    char *operand = strtok(NULL, ",");
    while (operand != NULL) {
        parseOperand(operand, &instr->operands[instr->operand_count]);
        instr->operand_count++;
        operand = strtok(NULL, ",");
    }
}