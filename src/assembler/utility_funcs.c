
#include "utility_funcs.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "definitions.h"

/*
 * Takes a string and will remove all whitespace charaters from it
 */
void removeWhitespace(char *str) {
    int start = 0;
    int end = strlen(str) - 1;
    while (str[start] == ' ' || str[start] == '\n' || str[start] == '\r') {
        start++;
    }

    while (end >= start && (str[end] == ' ' || str[end] == '\n' || str[end] == '\r')) {
        end--;
    }

    for (int i = 0; i<=end - start; i++) {
        str[i] = str[start+i];
    }
    str[end - start + 1] = '\0';
}

/*
 * Takes in a string and will return a pointer to the next non-whitespace character
 */
char *skipWhitespace(char *str) {
    while (*str == ' ' || *str == '\n') {
        str++;
    }
    return str;
}

/*
 * Returns the enum type of instruction based off of the mnemonic
 */
instr_type_t decodeGroup(char *mnemonic) {
    // ARITH
    if (strcmp(mnemonic, "add") == 0 || strcmp(mnemonic, "adds") == 0 ||
          strcmp(mnemonic, "sub") == 0 || strcmp(mnemonic, "subs") == 0 ||
          strcmp(mnemonic, "cmp") == 0 || strcmp(mnemonic, "cmn") == 0 ||
          strcmp(mnemonic, "neg") == 0 || strcmp(mnemonic, "negs") == 0) {
        return ARITHMETIC;
          }
    //LOGICAL
    if (strcmp(mnemonic, "and") == 0 || strcmp(mnemonic, "ands") == 0 ||
          strcmp(mnemonic, "bic") == 0 || strcmp(mnemonic, "bics") == 0 ||
          strcmp(mnemonic, "eor") == 0 || strcmp(mnemonic, "eon") == 0 ||
          strcmp(mnemonic, "orr") == 0 || strcmp(mnemonic, "orn") == 0 ||
          strcmp(mnemonic, "tst") == 0 || strcmp(mnemonic, "mvn") == 0 ||
          strcmp(mnemonic, "mov") == 0) {
        return LOGICAL;
          }
    //WIDE_MOVE
    if (strcmp(mnemonic, "movn") == 0 || strcmp(mnemonic, "movz") == 0 ||
          strcmp(mnemonic, "movk") == 0) {
        return WIDE_MOVE;
          }
    //MULTIPLY
    if (strcmp(mnemonic, "madd") == 0 || strcmp(mnemonic, "msub") == 0 ||
          strcmp(mnemonic, "mul") == 0 || strcmp(mnemonic, "mneg") == 0) {
        return MULTIPLY;
          }
    //BRANCH
    if (strcmp(mnemonic, "b") == 0 || strcmp(mnemonic, "br") == 0 ||
          strncmp(mnemonic, "b.", 2) == 0) {
        return BRANCH;
          }
    //SDT
    if (strcmp(mnemonic, "ldr") == 0 || strcmp(mnemonic, "str") == 0) {
        return SDT;
    }
    //DIRECTIVE
    if (strcmp(mnemonic, ".int") == 0) {
        return DIRECTIVE;
    }

    fprintf(stderr, "unknown mnemonic");
    exit(EXIT_FAILURE);
}

/*
 * Returns the address associated with provided label
 */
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
