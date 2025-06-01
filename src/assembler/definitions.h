
#ifndef DEFINITIONS_H
#define DEFINITIONS_H

#define MAX_LINE_LEN 256
#define MAX_OPERANDS 4
#define MAX_LABELS 128
#define MAX_INSTRUCTIONS 256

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
  } op_type_t;

typedef struct {
    // operand type
    op_type_t type;
    // union containing operand info, regNum, imm_val, label, memory_val
    union {
        int reg_num;
        int64_t imm;
        char label[32];
        // Not sure how to store memory operands. Potentially a struct with the register and the offset???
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


#endif //DEFINITIONS_H
