
#ifndef DEFINITIONS_H
#define DEFINITIONS_H

#define NUM_REGISTERS 35
#define MEMORY_SIZE 2097152
#define PC_INCREMENT 4

// Special registers
#define ZR 31
#define PC 32
#define SP 33
#define PSTATE 34 //need to define a way to set each state

// FIRST_BITS
#define FIRST_BIT 0x1
#define FIRST_5_BITS 0x1F
#define FIRST_8_BITS 0xFF
#define FIRST_9_BITS 0x1FF
#define FIRST_12_BITS 0xFFF
#define FIRST_19_BITS 0x7FFFF

#define HALT_INSTR 0x8a000000

typedef enum {
    BRANCH,
    SDT,
    DPI_REG,
    DPI_IMM
} instr_t;

typedef struct {
    uint8_t rd;
    uint8_t rn;
    uint8_t rm;
    uint8_t ra;
    uint8_t rt;
    uint8_t xn;

    uint8_t opi;
    uint8_t opc;
    uint8_t opr;
    uint8_t M;
    uint8_t L;
    uint8_t U;
    uint8_t cond;

    uint8_t sf;
    // 14 bytes
    // for sh, apply fist during decode and then save shifted value in operand
    int is_Arith;
    int is_WMove;
    int is_BL;
    int is_Mul;
    // 16 bytes

    uint32_t operand;
} decoded_t;

typedef struct {
    uint64_t *registers;
    uint8_t *memory;
    decoded_t *decode_info;

    uint32_t instruction;
    instr_t instr_type;


    int fetched;
    int decoded;
    int terminated;
} state_t;



#endif //DEFINITIONS_H
