#ifndef DEFINITIONS_H
#define DEFINITIONS_H

#define NUM_REGISTERS 35
#define MEMORY_SIZE 2097152
#define PC_INCREMENT 4

// Special registers
#define ZR 31
#define PC 32
#define SP 33
#define PSTATE 34

// FIRST_BITS
#define FIRST_8_BITS 0xFF
#define FIRST_9_BITS 0x1FF
#define FIRST_19_BITS 0x7FFFF

#define HALT_INSTR 0x8a000000

// bitmasks to retrieve certain bits from the instruction
#define FIRST_BIT     0x00000001
#define FIRST_2_BITS  0x00000003
#define FIRST_3_BITS  0x00000007
#define FIRST_5_BITS  0x0000001f
#define FIRST_12_BITS 0x00000fff
#define FIRST_16_BITS 0x0000ffff
#define FIRST_32_BITS 0xffffffff
#define ALL_64_BITS   0xffffffffffffffff


// PSTATE Flags
#define N 0x80000000
#define Z 0x40000000
#define C 0x20000000
#define V 0x10000000

typedef enum {
    BRANCH,
    SDT,
    DPI_REG,
    DPI_IMM,
    HALT
} instr_t;
//
// typedef struct {
//     uint8_t rd, rn, rm;
//     uint32_t operand;
//     int is_Arith;
//     int is_BL;
//     int is_Mul;
// } dpi_reg_t;
//
// typedef struct {
//     uint8_t rd, rn, rm;
//     uint32_t operand;
//     int is_Arith;
//     int is_Mul;
// } dpi_reg_t;
//
// typedef struct {
//     uint8_t rd, rn;
//     uint32_t imm;
//     int is_WMove;
// } dpi_imm_t;
//
// typedef struct {
//     uint8_t rt;
//     int is_BL;
// } branch_t;

typedef struct {
    uint8_t cond;
    uint8_t L;
    uint8_t U;
} sdt_t;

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
    uint8_t sh;

    uint8_t hw;
    int64_t offset;
    // 14 bytes
    // for sh, apply fist during decode and then save shifted value in operand
    int is_Arith;
    int is_WMove;
    int is_BL;
    int is_Mul;
    int is_Cond;
    int is_Reg;
    // 16 bytes

    uint32_t operand;
} decoded_t;

// typedef struct {
//     instr_t type;
//     uint32_t operand;
//     union {
//         dpi_reg_t dpi_reg;
//         dpi_imm_t dpi_imm;
//         branch_t branch;
//         sdt_t sdt;
//     } instr;
// } decoded_t;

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

// My idea ///////////////////////////////////
/*
typedef struct {
    uint8_t rt, xn, L, U, sf;
    uint32_t operand;
} SDT_inf;

typedef struct {
	uint8_t rd, rn, opi, opc, sf;
    int is_Arith, is_WMove;
    uint32_t operand;
} DPImm_inf;

typedef struct {
    uint8_t rd, rn, rm, ra, opc, M, sf;
    int is_Arith, is_Mul, is_BL;
    uint32_t operand;
} DPReg_inf;

typedef struct {
    uint8_t xn, cond;
    uint32_t operand;
} Branch_inf;

typedef union {
	SDT_inf SDT;
	DPImm_inf DPImm;
	DPReg_inf DPReg;
	Branch_inf Branch;
} decoded_t;

typedef struct {
    uint64_t *registers;
    uint8_t *memory;
    decoded_t *decode_info;
    uint32_t instruction;
	// acts as tag
    instr_t instr_type;

    int fetched;
    int decoded;
    int terminated;
} state_t;
*/
typedef enum {
    ADD,
    ADDS,
    SUB,
    SUBS,
} dpi_arith_ins;

typedef enum {
    MOVN = 0,
    MOVZ = 2,
    MOVK = 3,
} dpi_wmov_ins;

typedef enum {
    ARITH = 2,
    WMOVE = 5,
} dpi_imm_types;


#endif //DEFINITIONS_H
