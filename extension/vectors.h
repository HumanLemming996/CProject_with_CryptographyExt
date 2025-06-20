
#ifndef VECTORS_H
#define VECTORS_H

#define LWE_DIM 128
#define LWE_NUM_BITS 16
#define NUM_CIPHER_BATCHES 129

#define SERIALIZED_SINGLE_BATCH_ELEMENTS (1 + LWE_DIM + 1 + LWE_NUM_BITS)
#define TOTAL_ENCRYPTED_KEY_ELEMENTS (NUM_CIPHER_BATCHES * SERIALIZED_SINGLE_BATCH_ELEMENTS)

#include <stdint.h>

typedef struct {
  int *data; // array of size dimension.
  int dim;
} Vector; // Column Vector

typedef struct {
  Vector **columns; // 3rd row 2nd col - Matrix.columns[2]->data[3]
  int nrows; // dim of each Vectors
  int ncols; // num of Vectors
} Matrix;

typedef Vector* Secret;

// Holds the primary key pair (A, b), which is then given to the sender to use.
typedef struct {
  Matrix *A;
  Vector *b;
} keyPair;

typedef struct {
  Vector *u;
  int v;
} Cipher;

// Batch bits together to reduce file size of ciphertext.
typedef struct {
  Vector *u;
  int *v;
  int numBits;
} CipherBatch;

typedef struct {
  int u_dim;
  uint16_t u_data[128];
  int v[128];
  int numBits;
} FlatCipherBatch;


Vector *makeEmptyVector(int dimension);
void freeVector(Vector *vec);
void setVector(Vector *vect, int *data);
Vector *addVectors(Vector *v1, Vector *v2);
int dotProduct(Vector *v1, Vector *v2);
void applyVect(Vector *v, void (*f)(int*));
Vector *transformCopy(Vector *v, int (*f)(int));
Vector *scalarMult(int scalar, Vector *v);
void printVector(Vector *v);
Vector *subVectors(Vector *v1, Vector *v2);
void vectorMod(Vector *v, int q);
int equalVector(Vector *v1, Vector *v2);

Matrix *createMatrix(int row, int column);
void freeMatrix(Matrix *m);
Matrix *transpose(Matrix *m);
void matrixMod(Matrix *m, int q);
void printMatrix(Matrix *m);

Vector *genRandomVector(int dim);
Matrix *makeCirculantMatrix(const Vector *seed, const Vector *offsets);
Vector *multMatVec(Matrix *m, Vector *v);
Vector *genNoiseVector(int dim);

typedef Vector *Secret;

Secret genSecret(int dim);
Matrix *genPublicMatrix(int row, int column);
Vector *genMask(int dim);
void copyVector(Vector *dest, Vector *src);
void copyMatrix(Matrix *dest, Matrix *src);

keyPair *makeEmptyPair(int row, int column);
keyPair *genKeyPair(Matrix *a, Secret s);
void freeKeyPair(keyPair *pair);
CipherBatch *deserializeBatch(uint16_t *binary);
char *decryptBatch(CipherBatch *cipher, Secret s);
uint16_t *serializeBatch(CipherBatch *batch);
CipherBatch *encryptBatch(char *str, keyPair *pair);

Cipher *encryptBit(uint8_t bit, keyPair *pair);
uint8_t decryptBit(Cipher *cipher, Secret s);
void freeCipher(Cipher *cipher);
void freeCipherArr(Cipher **arr);
void freeCipherStr(Cipher ***ciphStr);

Cipher **encryptChar(char c, keyPair *pair);
char decryptChar(Cipher **cipher, Secret s);
Cipher ***encryptStr(char *str, keyPair *pair);
char *decryptStr(Cipher ***cipher, Secret s);

extern const int batchCharSize;
extern const int batchSize;

CipherBatch *encryptBatch(char *str, keyPair *pair);
CipherBatch *encryptSingle16(uint16_t *number, keyPair *pair);
CipherBatch **encrypt16(uint16_t *numbers, keyPair *pair, int size);
uint16_t *decryptSingle16(CipherBatch *cipher, Secret s);
uint16_t **decrypt16(CipherBatch **batches, Secret s, int size);
char *decryptBatch(CipherBatch *cipher, Secret s);
void freeCipherBatch(CipherBatch *c);

uint16_t *serializeBatch(CipherBatch *batch);
CipherBatch *deserializeBatch(uint16_t *binary);
FlatCipherBatch serializeCipherBatch(CipherBatch *cb);
CipherBatch *deserializeCipherBatch(FlatCipherBatch *fcb);
void freeCipherBatch2(CipherBatch* cb);

#endif //VECTORS_H
