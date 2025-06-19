
#ifndef VECTORS_H
#define VECTORS_H
#include <stdint.h>

#define BATCH_SIZE 64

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
void vectorMod(Vector *v, int q);
Vector *genRandomVector(int dim);
Vector *genNoiseVector(int dim);

// pure matrix funcs
Matrix *createMatrix(int row, int column);
void freeMatrix(Matrix *m);
void matrixMod(Matrix *m, int q);
void printMatrix(Matrix *m);
Matrix *transpose(Matrix *m);
Vector *multMatVec(Matrix *m, Vector *v);

Secret genSecret(int dim);
Matrix *genPublicMatrix(int row, int column);
Vector *genMask(int dim);

void copyVector(Vector *dest, Vector *src);
void copyMatrix(Matrix *dest, Matrix *src);
keyPair *makeEmptyPair(int row, int column);
keyPair *genKeyPair(Matrix *a, Secret s);
Cipher *encryptBit(uint8_t bit, keyPair *pair);
uint8_t decryptBit(Cipher *cipher, Secret s);

void freeCipher(Cipher *cipher);
void freeKeyPair(keyPair *pair);
CipherBatch *deserializeBatch(uint16_t *binary);
char *decryptBatch(CipherBatch *cipher, Secret s);
uint16_t *serializeBatch(CipherBatch *batch);
CipherBatch *encryptBatch(char *str, keyPair *pair);



#endif //VECTORS_H
