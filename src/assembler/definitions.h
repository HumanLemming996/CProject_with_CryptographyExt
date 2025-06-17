
#ifndef DEFINITIONS_H
#define DEFINITIONS_H

#include <stdint.h>

#define MAX_LINE_LEN 256
#define MAX_OPERANDS 4
#define MAX_LABELS 128
#define MAX_INSTRUCTIONS 256

#define ZR 31

// FIRST_BITS
#define FIRST_5_BITS 0x1F
#define FIRST_19_BITS 0x7FFFF
#define FIRST_26_BITS 0x03FFFFFF

typedef enum {
    DATA_PROCESSING,
    ARITHMETIC,
    LOGICAL,
    WIDE_MOVE,
    MULTIPLY,
    BRANCH,
    SDT,
    DIRECTIVE,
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

typedef enum {
    ONE_REGISTER, // [reg]
    TWO_REGISTER, // [reg1, reg2]
    REG_IMM    // [reg, imm]
} mem_type;

typedef struct {
    // operand type
    op_type_t type;

    // union containing operand info, regNum, imm_val, label, memory_val
    union {
        //REGISTER operand
        struct {
            int reg_num;
            uint8_t sf;
        } reg_info;

        //IMMEDIATE operand
        int64_t imm;

        //SHIFT operand
        struct {
            int amount;
            shift_t shift_type;
        } shift;

        //LABEL operand
        char label[32];

        //MEMORY operand
        struct {
            mem_type type;
            int reg1;
            int reg2;
            int64_t offset;
            int isPre;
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
