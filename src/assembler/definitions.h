
#ifndef DEFINITIONS_H
#define DEFINITIONS_H

#define MAX_LINE_LEN 256
#define MAX_OPERANDS 4
#define MAX_LABELS 128
#define MAX_INSTRUCTIONS 256

#include <stdint.h>

typedef enum {
    DATA_PROCESSING,
    ARITHMETIC,
    LOGICAL,
    WIDE_MOVE,
    MULTIPLY,
    BRANCH,
    SDT,
  } instr_type_t;

typedef enum {
    REGISTER,
    IMMEDIATE,
    LABEL,
    MEMORY,
    SHIFT,
  } op_type_t;

typedef enum {
    LSL,
    LSR,
    ASR,
    ROR,
} shift_t;

typedef struct {
    // operand type
    op_type_t type;

    // union containing operand info, regNum, imm_val, label, memory_val
    union {
        int reg_num;
        int64_t imm;
        struct {
            int amount;
            shift_t shift_type;
        } shift;
        char label[32];
        struct {
            int reg;
            int64_t offset;
        } memory;
    } value;
} operand_t;

typedef struct {
    char mnemonic[8];
    instr_type_t type;
    operand_t operands[MAX_OPERANDS];
    int operand_count;
    uint32_t address;
    int line_num;
} instruction_t;

typedef struct {
    char name[32];
    uint32_t address;
} label_t;

extern label_t labels[];
extern int label_count;

#endif //DEFINITIONS_H
