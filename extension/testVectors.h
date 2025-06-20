#include <stdint.h>
#include "vectors.h"

#ifndef TESTVECTORS_H
#define TESTVECTORS_H

void dotTest(void);
void addTest(void);
void subTest(void);
void vecModTest(void);
void matrixModTest(void);
void genRandomTest(void);
void genSecretTest(void);
void transposeDimTest(void);
void transposeTest(void);
void encryptingBitXTest(uint8_t x);
void encryptingBit0Test(void);
void encryptingBit1Test(void);
void serialisationTest(char *str);
void summary(void);

// Helper function prototypes
int equalVector(Vector *v1, Vector *v2);
int equalCipherBatch(CipherBatch *c1, CipherBatch *c2);

#endif //TESTVECTORS_H
