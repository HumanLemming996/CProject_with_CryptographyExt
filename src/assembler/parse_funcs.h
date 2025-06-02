
#ifndef PARSE_FUNCS_H
#define PARSE_FUNCS_H
#include "definitions.h"

void parseOperand(char *operand_str, operand_t *operand);
void parseInstruction(char *line, instruction_t *instr);

#endif //PARSE_FUNCS_H
