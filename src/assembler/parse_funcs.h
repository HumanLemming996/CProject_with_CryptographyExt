
#ifndef PARSE_FUNCS_H
#define PARSE_FUNCS_H
#include "definitions.h"

void parseOperand(char *operand_str, operand_t *operand);
void parseInstruction(char *line, instruction_t *instr);
int64_t parseImmediate(char *str);

#endif //PARSE_FUNCS_H
