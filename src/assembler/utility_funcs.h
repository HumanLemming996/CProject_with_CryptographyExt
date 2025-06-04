
#ifndef UTILITY_FUNCS_H
#define UTILITY_FUNCS_H
#include "definitions.h"
#include <stdint.h>

void removeWhitespace(char *str);
char *skipWhitespace(char *str);
instr_type_t decodeGroup(char *mnemonic);
int findLabel(char *name);

#endif //UTILITY_FUNCS_H
