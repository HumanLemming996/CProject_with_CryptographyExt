
#ifndef VECTORS_H
#define VECTORS_H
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

// pure vector funcs
Vector *makeEmptyVector(int dimension);

void setVector(Vector *vect, int *data);
Vector *addVectors(Vector *v1, Vector *v2);
Vector *subVectors(Vector *v1, Vector *v2);
int dotProduct(Vector *v1, Vector *v2);
void applyVect(Vector *v, void (*f)(int*));
Vector *transformCopy(Vector *v, int (*f)(int));
Vector *scalarMult(int scalar, Vector *v);
void printVector(Vector *v);
void vectorMod(Vector *v, int q);


// pure matrix funcs
Matrix *createMatrix(int row, int column);

void matrixMod(Matrix *m, int q);
void printMatrix(Matrix *m);
Matrix *transpose(Matrix *m);
Vector *multMatVec(Matrix *m, Vector *v);

// generate random
Vector *genRandomVector(int dim);
Vector *genNoiseVector(int dim);
Secret genSecret(int dim);
Matrix *genPublicMatrix(int row, int column);
Vector *genMask(int dim);

void copyVector(Vector *dest, Vector *src);
void copyMatrix(Matrix *dest, Matrix *src);
keyPair *makeEmptyPair(int row, int column);
keyPair *genKeyPair(Matrix *a, Secret s);

// Frees
void freeVector(Vector *vec);
void freeMatrix(Matrix *m);
void freeCipher(Cipher *cipher);
void freeKeyPair(keyPair *pair);
void freeCipherArr(Cipher **arr);
void freeCipherStr(Cipher ***ciphStr);
void freeCipherBatch(CipherBatch *c);

// Encryption
Cipher *encryptBit(uint8_t bit, keyPair *pair);
uint8_t decryptBit(Cipher *cipher, Secret s);
Cipher **encryptChar(char c, keyPair *pair);
char decryptChar(Cipher **cipher, Secret s);
Cipher ***encryptStr(char *str, keyPair *pair);
char *decryptStr(Cipher ***cipher, Secret s);
CipherBatch *encryptBatch(char *str, keyPair *pair);
char *decryptBatch(CipherBatch *cipher, Secret s);

// Serialisation
uint16_t *serializeBatch(CipherBatch *batch);
CipherBatch *deserializeBatch(uint16_t *binary);

void printCipher(Cipher *cipher);
void printCipherStr(Cipher ***cipher);
void printCipherBatch(CipherBatch *c);


#endif //VECTORS_H
