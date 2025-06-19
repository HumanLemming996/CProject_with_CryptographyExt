
#include "vectors.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#define BATCHSIZE 128

// Initialise n dimension 0-vector
Vector *makeEmptyVector(int dimension) {
  Vector *new = malloc(sizeof(Vector));
  assert(new != NULL);
  new->dim = dimension;
  new->data = calloc(new->dim, sizeof(int));
  assert(new->data != NULL);
  return new;
}

void freeVector(Vector *vec) {
  free(vec->data);
  free(vec);
}

// Assumes that data is the same dimension
void setVector(Vector *vect, int *data) {
  for (int i = 0; i < vect->dim; i++) {
    vect->data[i] = data[i];
  }
}

// Pre-Cond: non-null vectors and same dim
Vector *addVectors(Vector *v1, Vector *v2) {
  assert(v1->dim == v2->dim);
  assert(v1 != NULL && v2 != NULL && v1->data != NULL && v2->data != NULL);
  Vector *v = makeEmptyVector(v1->dim);
  for (int i = 0; i < v1->dim; i++) {
    v->data[i] = v1->data[i] + v2->data[i];
  }
  return v;
}

int dotProduct(Vector *v1, Vector *v2) {
  if (v1 == NULL || v2 == NULL) {
    exit(EXIT_FAILURE);
  }
  int result = 0;
  for (int i=0; i < v1->dim; i++) {
    result += v1->data[i] * v2->data[i];
  }
  return result;
}

void applyVect(Vector *v, void (*f)(int*)) {
  for (int i=0; i < v->dim; i++) {
    f(&v->data[i]);
  }
}

Vector *transformCopy(Vector *v, int (*f)(int)) {
  Vector *new = makeEmptyVector(v->dim);
  for (int i=0; i < v->dim; i++) {
    new->data[i] = f(v->data[i]);
  }
  return new;
}

Vector *scalarMult(int scalar, Vector *v) {
  Vector *new = makeEmptyVector(v->dim);
  for (int i=0; i < v->dim; i++) {
    new->data[i] = v->data[i] * scalar;
  }
  return new;
}

void printVector(Vector *v) {
  printf("[");
  for (int i = 0; i < v->dim - 1; i++) {
    printf("%d, ", v->data[i]);
  }
  printf("%d]^T\n", v->data[v->dim - 1]);
  printf("dim of vector: %d", v->dim);
}

Vector *subVectors(Vector *v1, Vector *v2) {
  Vector *v = scalarMult(-1, v2);
  Vector *res = addVectors(v1, v);
  freeVector(v);
  return res;
}

void vectorMod(Vector *v, int q) {
  for (int i = 0; i < v->dim; i++) {
    v->data[i] = ((v->data[i] % q) + q) % q;
  }
}

Matrix *createMatrix(int row, int column) {
  Matrix *new = malloc(sizeof(Matrix));
  assert(new != NULL);
  new->nrows = row;
  new->ncols = column;
  new->columns = calloc(new->ncols, sizeof(Vector *));
  for (int i = 0; i < column; i++) {
    Vector *col = makeEmptyVector(row);
    new->columns[i] = col;
  }
  return new;
}

void freeMatrix(Matrix *m) {
  for (int i = 0; i < m->ncols; i++) {
    freeVector(m->columns[i]);
  }
  free(m->columns);
  free(m);
}

Matrix *transpose(Matrix *m) {
  Matrix *new = createMatrix(m->ncols, m->nrows);
  for (int col = 0; col < m->ncols; col++) {
    for (int row = 0; row < m->nrows; row++) {
      new->columns[row]->data[col] = m->columns[col]->data[row];
    }
  }
  return new;
}

void matrixMod(Matrix *m, int q) {
  for (int i = 0; i < m->ncols; i++) {
    vectorMod(m->columns[i], q);
  }
}

void printMatrix(Matrix *m) {
  for (int i = 0; i < m->nrows; i++) {
    printf("[");
    for (int j = 0; j < m->ncols-1; j++) {
      printf("%d, ", m->columns[j]->data[i]);
    }
    printf("%d]\n", m->columns[m->ncols-1]->data[i]);
  }
}

// Makes the secret vector s with dim
Vector *genRandomVector(int dim) {
  Vector *new = makeEmptyVector(dim);
  for (int i = 0; i < dim; i++) {
    new->data[i] = rand(); // placeholder rand() call since not acc crypto secure
  }
  return new;
}

// Uses a randomly generated vector along w
Matrix *makeCirculantMatrix(const Vector *seed, const Vector *offsets) {
  const int n = seed->dim;
  Matrix *circ = createMatrix( n, n );
  for (int col = 0; col < n; col++) {
    for (int row = 0; row < n; row++) {
      const int base_offset = (row - col + n) % n;
      const int random_offset = offsets->data[row];
      const int final_offset = (base_offset + random_offset) % n;
      circ->columns[col]->data[row] = seed->data[final_offset];
     }
  }
  return circ;
}

Vector *multMatVec(Matrix *m, Vector *v) {
  assert(m->ncols == v->dim);
  Vector *new = makeEmptyVector(m->nrows);
  for (int i = 0; i < m->nrows; i++) {
    for (int j = 0; j < v->dim; j++) {
      new->data[i] += v->data[j] * m->columns[j]->data[i];
    }
  }
  return new;
}

// Generates the error vector, e
Vector *genNoiseVector(int dim) {
  Vector *new = genRandomVector(dim);
  vectorMod(new, 7); // Resultant ints are all between 0 and 6
  Vector *threeVect = makeEmptyVector(dim);
  for (int i =0; i < dim; i++) {
    threeVect->data[i] = 3;
  }
  Vector *res = subVectors(new, threeVect);
  freeVector(new);
  freeVector(threeVect);
  return res;
}

int q = 1013;

// Generate secret vector s
Secret genSecret(int dim) {
  Secret s = genRandomVector(dim);
  vectorMod(s, q);
  return s;
}

Matrix *genPublicMatrix(int row, int column) {
  Matrix *new = malloc(sizeof(Matrix));
  assert(new != NULL);
  new->nrows = row;
  new->ncols = column;
  new->columns = calloc(new->ncols, sizeof(Vector *));
  for (int i = 0; i < column; i++) {
    Vector *col = genSecret(row);
    new->columns[i] = col;
  }
  return new;
}

// Generates the x vector, to act as a binary mask - all values either 0 or 1
Vector *genMask(int dim) {
  Vector *mask = genRandomVector(dim);
  assert(mask != NULL);
  vectorMod(mask,2);
  return mask;
}

void copyVector(Vector *dest, Vector *src) {
  assert(dest->dim == src->dim);
  for (int i = 0; i < src->dim; i++) {
    dest->data[i] = src->data[i];
  }
}

void copyMatrix(Matrix *dest, Matrix *src) {
  assert(dest->ncols == src->ncols && dest->nrows == src->nrows);
  for (int i = 0; i < src->ncols; i++) {
    assert(dest->columns[i] != NULL && src->columns[i] != NULL);
    copyVector(dest->columns[i], src->columns[i]);
  }
}

keyPair *makeEmptyPair(int row, int column) {
  keyPair *pair = malloc(sizeof(keyPair));
  assert(pair != NULL);
  pair->A = createMatrix(row, column);
  pair->b = makeEmptyVector(row);
  return pair;
}

keyPair *genKeyPair(Matrix *a, Secret s) {
  keyPair *pair = makeEmptyPair(a->nrows, a->ncols);
  copyMatrix(pair->A, a);
  Vector *error = genNoiseVector(a->nrows);
  Vector *as = multMatVec(a, s);
  Vector *res = addVectors(as, error);
  freeVector(pair->b);
  pair->b = res;
  vectorMod(pair->b, q);
  freeVector(as);
  freeVector(error);
  return pair;
}

// Ax, bx + [q/2]m
Cipher *encryptBit(uint8_t bit, keyPair *pair) {
  if (pair == NULL || pair->A == NULL || pair->b == NULL) {
    exit(EXIT_FAILURE);
  }
  Cipher *new = malloc(sizeof(Cipher));
  assert(new != NULL);
  Vector *mask = genMask(pair->A->ncols);
  Matrix *trans = transpose(pair->A);
  new->u = multMatVec(trans,mask);
  new->v = dotProduct(pair->b, mask);
  new->v += bit * (q/2);
  vectorMod(new->u, q);
  new->v = (new->v + q) % q;
  freeVector(mask);
  freeMatrix(trans);
  return new;
}

uint8_t decryptBit(Cipher *cipher, Secret s) {
  int su = dotProduct(s, cipher->u);
  int c = cipher->v - su;
  c = ((c % q) + q) % q;
  uint8_t m;
  if (q/4 > c || c > 3*q/4) {
    m = 0;
  } else {
    m = 1;
  }
  return m;
}

void freeCipher(Cipher *cipher) {
  freeVector(cipher->u);
  free(cipher);
}

void freeCipherArr(Cipher **arr) {
  for (int i = 0; arr[i] != NULL; i++) {
    freeCipher(arr[i]);
  }
}

void freeCipherStr(Cipher ***ciphStr) {
  for (int i = 0; ciphStr[i] != NULL; i++) {
    freeCipherArr(ciphStr[i]);
  }
}

void freeCipherBatch(CipherBatch *c) {
  freeVector(c->u);
  free(c->v);
  free(c);
}

void freeKeyPair(keyPair *pair) {
  freeMatrix(pair->A);
  freeVector(pair->b);
  free(pair);
}

Cipher **encryptChar(char c, keyPair *pair) {
  Cipher **new = calloc(8, sizeof(Cipher *));
  assert(new != NULL);
  for (int i = 0; i < 8; i++) {
    uint8_t mask = 1 << i;
    uint8_t bit = (c & mask) >> i;
    //printf("%d", bit);
    new[i] = encryptBit(bit, pair);
  }
  return new;
}

char decryptChar(Cipher **cipher, Secret s) {
  uint8_t res = 0;
  for (int i = 0; i < 8; i++) {
    uint8_t bit = decryptBit(cipher[i], s);
    //printf("%d", bit);
    res += bit << i;
  }
  printf("\n");
  return (char) res;
}

Cipher ***encryptStr(char *str, keyPair *pair) {
  int length = strlen(str) + 1;
  Cipher ***new = calloc(length, sizeof(Cipher **));
  assert(new != NULL);
  for (int i = 0; i < length; i++) {
    new[i] = encryptChar(str[i], pair);
  }
  new[length] = NULL;
  return new;
}

char *decryptStr(Cipher ***cipher, Secret s) {
  int length = 0;
  for (int i = 0; cipher[i] != NULL; i++) {length++;}

  char *res = calloc(length +1, sizeof(char));
  for (int i = 0; cipher[i] != NULL; i++) {
    char c = decryptChar(cipher[i], s);
    res[i] = c;
  }
  res[length] = '\0';
  return res;
}

const int batchCharSize = 32;
const int batchSize = batchCharSize * 8;

// after 128 bits, new x is generated
CipherBatch *encryptBatch(char *str, keyPair *pair) {
  CipherBatch *batch = malloc(sizeof(CipherBatch));
  batch->numBits = strlen(str) * 8 > batchSize ? batchSize : strlen(str) * 8;
  Vector *mask = genMask(pair->A->ncols);
  Matrix *trans = transpose(pair->A);
  batch->u = multMatVec(trans,mask);
  vectorMod(batch->u, q);
  int *vs = malloc(batch->numBits * sizeof(int));
  for (int i = 0; i < batch->numBits; i++) {
    int byteIdx = i / 8;                       //...
    int bitIdx = 7 - (i % 8);  // extract MSB first
    int bit = (str[byteIdx] >> bitIdx) & 1;    //...
    vs[i] = dotProduct(pair->b, mask);
    vs[i] += bit * (q/2);
    vs[i] = (vs[i] + q) % q;
  }
  batch->v = vs;
  freeVector(mask);
  freeMatrix(trans);
  return batch;
}

CipherBatch *encryptSingle16(uint16_t *number, keyPair *pair) {
  CipherBatch *batch = malloc(sizeof(CipherBatch));
  batch->numBits = 16;
  Vector *mask = genMask(pair->A->ncols);
  Matrix *trans = transpose(pair->A);
  batch->u = multMatVec(trans,mask);
  vectorMod(batch->u, q);
  int *vs = malloc(batch->numBits * sizeof(int));
  for (int i = 0; i < batch->numBits; i++) {
    int byteIdx = i / 16;                       //...
    int bitIdx = 15 - (i % 16);  // extract MSB first
    int bit = (number[byteIdx] >> bitIdx) & 1;    //...
    vs[i] = dotProduct(pair->b, mask);
    vs[i] += bit * (q/2);
    vs[i] = (vs[i] + q) % q;
  }
  batch->v = vs;
  freeVector(mask);
  freeMatrix(trans);
  return batch;
}

CipherBatch **encrypt16(uint16_t *numbers, keyPair *pair, int size) {
  CipherBatch **batches = malloc(size * sizeof(CipherBatch *));
  for (int i = 0; i < size; i++) {
    batches[i] = encryptSingle16(&numbers[i], pair);
  }
  return batches;
}

uint16_t *decryptSingle16(CipherBatch *cipher, Secret s) {
  int su = dotProduct(s, cipher->u);
  int nBits = cipher->numBits;
  int nChar = nBits / 16;
  uint16_t *str = malloc(sizeof (uint16_t) * (nChar));
  assert(str != NULL);
  for (int chrId = 0; chrId < nChar; chrId++) {
    uint16_t chr = 0;
    for (int bit = 0; bit < 16; bit++) {
      int c = cipher->v[(chrId * 16) + bit] - su;
      c = ((c % q) + q) % q;
      uint8_t m;
      if (q/4 > c || c > 3*q/4) {
        m = 0;
      } else {
        m = 1;
      }
      chr |= m << (15-bit);
    }
    str[chrId] = chr;
  }
  return str;
}

uint16_t **decrypt16(CipherBatch **batches, Secret s, int size) {
  uint16_t **numbers = malloc(size * sizeof(uint16_t*));
  for (int i = 0; i < size; i++) {
    numbers[i] = decryptSingle16(batches[i], s);
  }
  return numbers;
}

char *decryptBatch(CipherBatch *cipher, Secret s) {
  int su = dotProduct(s, cipher->u);
  int nBits = cipher->numBits;
  int nChar = nBits / 8;
  char *str = malloc(sizeof (char) * (nChar + 1));
  assert(str != NULL);
  for (int chrId = 0; chrId < nChar; chrId++) {
    char chr = 0;
    for (int bit = 0; bit < 8; bit++) {
      int c = cipher->v[(chrId * 8) + bit] - su;
      c = ((c % q) + q) % q;
      uint8_t m;
      if (q/4 > c || c > 3*q/4) {
        m = 0;
      } else {
        m = 1;
      }
      chr |= m << (7-bit);
    }
    str[chrId] = chr;
  }
  str[nChar] = '\0';
  return str;
}

uint16_t *serializeBatch(CipherBatch *batch) {
  printf("DEBUG: Entered sb\n");
  uint16_t numBits = batch->numBits;
  printf("1\n");
  uint16_t dim = batch->u->dim;
  printf("2\n");
  int size = 2 + dim + numBits;
  printf("DEBUG: Size calculated\n");
  uint16_t *binary = malloc(size * sizeof(uint16_t));
  //assert(binary != NULL);
  printf("DEBUG: Assertion passed\n");
  binary[0] = dim;
  printf("DEBUG: Malloc and assertion finished\n");
  for (int i = 0; i < dim; i++) {
    binary[i+1] = batch->u->data[i];
  }
  binary[dim+1] = numBits;
  printf("DEBUG: First loop finished\n");
  for (int i = 0; i < numBits; i++) {
    binary[dim + 2 + i] = batch->v[i];
  }
  printf("DEBUG: Everything works\n");
  freeCipherBatch(batch);
  printf("DEBUG: CipherBatch free\n");
  return binary;
}

CipherBatch *deserializeBatch(uint16_t *binary) {
  uint16_t dim = binary[0];
  // printf("Deserialise dim: %d", dim);
  uint16_t numBits = binary[dim+1];
  CipherBatch *batch = malloc(sizeof(CipherBatch));
  batch->u = malloc(sizeof(Vector));
  batch->u->data = malloc(sizeof(int) * dim);
  batch->u->dim = dim;
  batch->v = malloc(numBits * sizeof(int));
  batch->numBits = numBits;
  for (int i = 0; i < dim; i++) {
    batch->u->data[i] = binary[i+1];
  }
  for (int i = 0; i < numBits; i++) {
    batch->v[i] = binary[dim + 2 + i];
  }
  free(binary);
  return batch;
}

// TODO: Testing -----------------------------------

int numTests = 0;
int passed = 0;
int failed = 0;

void dotTest(void) {
  numTests++;
  Vector *v1 = makeEmptyVector(3);
  int data1[] = {1,2,3};
  setVector(v1, data1);
  Vector *v2 = makeEmptyVector(3);
  int data2[] = {4,5,6};
  setVector(v2, data2);
  int res = dotProduct(v1,v2);
  if (res == 32) {
    passed++;
    printf("OK: dotProduct\n");
  } else {
    failed++;
    printf("FAILED: dotProduct\n");
  }
  freeVector(v1);
  freeVector(v2);
}

void addTest(void) {
  numTests++;
  Vector *v1 = makeEmptyVector(3);
  Vector *v2 = makeEmptyVector(3);
  int data1[] = {1,2,3};
  int data2[] = {4,5,6};
  setVector(v1, data1);
  setVector(v2, data2);
  Vector *res = addVectors(v1, v2);
  freeVector(v1);
  freeVector(v2);
  if (res->data[0] == 5 && res->data[1] == 7 && res->data[2] == 9) {
    passed++;
    printf("OK: addVector\n");
  } else {
    failed++;
    printf("FAILED: addVector\n");
  }
  freeVector(res);
}

void subTest(void) {
  numTests++;
  Vector *v1 = makeEmptyVector(3);
  Vector *v2 = makeEmptyVector(3);
  int data1[] = {1,2,3};
  int data2[] = {4,5,6};
  setVector(v1, data1);
  setVector(v2, data2);
  Vector *res = subVectors(v1, v2);
  freeVector(v1);
  freeVector(v2);
  if (res->data[0] == -3 && res->data[1] == -3 && res->data[2] == -3) {
    passed++;
    printf("OK: subVector\n");
  } else {
    failed++;
    printf("FAILED: subVector\n");
  }
  freeVector(res);
}

void vecModTest(void) {
  numTests++;
  Vector *v1 = makeEmptyVector(3);
  int data1[] = {1000,-1,8};
  setVector(v1, data1);
  vectorMod(v1, 7);
  if (v1->data[0] == 6 && v1->data[1] == 6 && v1->data[2] == 1) {
    passed++;
    printf("OK: vectorMod\n");
  } else {
    failed++;
    printf("FAILED: vectorMod\n");
  }
  freeVector(v1);
}

void matrixModTest(void) {
  numTests++;
  Matrix *m1 = createMatrix(3, 2);
  int data1[] = {1000,-1,8};
  int data2[] = {527,-18,0};
  setVector(m1->columns[0], data1);
  setVector(m1->columns[1], data2);
  matrixMod(m1, 7);
  int checkCol0 = m1->columns[0]->data[0] == 6 &&
                  m1->columns[0]->data[1] == 6 &&
                  m1->columns[0]->data[2] == 1;
  int checkCol1 = m1->columns[1]->data[0] == 2 &&
                  m1->columns[1]->data[1] == 3 &&
                  m1->columns[1]->data[2] == 0;
  if (checkCol0 && checkCol1) {
    passed++;
    printf("OK: matrixMod\n");
  } else {
    failed++;
    printf("FAILED: matrixMod\n");
  }
  freeMatrix(m1);
}

void genRandomTest(void) {
  Vector *v = genRandomVector(3);
  printVector(v);
  freeVector(v);
}

void genSecretTest(void) {
  Vector *v = genSecret(3);
  printVector(v);
  freeVector(v);
}

void transposeDimTest(void) {
  numTests++;
  Matrix *m = createMatrix(3, 2);
  Matrix *trans = transpose(m);
  if (trans->nrows == m->ncols && trans->ncols == m->nrows) {
    passed++;
    printf("OK: transpose dimension\n");
  } else {
    failed++;
    printf("FAILED: transpose dimension\n");
  }
  freeMatrix(m);
  freeMatrix(trans);
}

void transposeTest(void) {
  numTests++;
  Matrix *m = createMatrix(3, 2);
  int data1[] = {1,2,3};
  int data2[] = {4,5,6};
  setVector(m->columns[0], data1);
  setVector(m->columns[1], data2);
  Matrix *trans = transpose(m);
  int checkRow0 = trans->columns[0]->data[0] == 1 && trans->columns[1]->data[0] == 2 && trans->columns[2]->data[0] == 3;
  int checkRow1 = trans->columns[0]->data[1] == 4 && trans->columns[1]->data[1] == 5 && trans->columns[2]->data[1] == 6;
  if (checkRow0 && checkRow1) {
    passed++;
    printf("OK: transpose\n");
  } else {
    failed++;
    printf("FAILED: transpose\n");
  }
  freeMatrix(m);
  freeMatrix(trans);
}

void encryptingBitXTest(uint8_t x) {
  numTests++;
  int correct = 0;
  for (int i = 0; i < 20; i++) {
    Secret s = genSecret(3);
    Matrix *A = genPublicMatrix(3, 3);
    keyPair *pair = genKeyPair(A, s);
    Cipher *uv = encryptBit(x, pair);
    uint8_t bit = decryptBit(uv, s);
    if (bit == x) {
      correct++;
    }
    freeKeyPair(pair);
    freeCipher(uv);
    freeMatrix(A);
    freeVector(s);
  }
  if (correct == 20) {
    passed++;
    printf("OK: encryptingBit for bit %d\n", x);
  } else {
    failed++;
    printf("FAILED: encryptingBit for bit %d\n", x);
  }
}

void encryptingBit0Test(void) {
  encryptingBitXTest(0);
}
void encryptingBit1Test(void) {
  encryptingBitXTest(1);
}

void printCipherBatch(CipherBatch *c) {
  printf("u:    ");
  printVector(c->u);
  printf("\n");
  printf("v:    ");
  for (int i = 0; i < c->numBits - 1; i++) {
    printf("%d, ", c->v[i]);
  }
  printf("%d", c->v[c->numBits - 1]);
  printf("\n");
  printf("numBits: %d\n", c->numBits);
}


int equalVector(Vector *v1, Vector *v2) {
  if (v1->dim != v2->dim) {
    return 0;
  }
  for (int i = 0; i < v1->dim; i++) {
    if (v1->data[i] != v2->data[i]) {
      return 0;
    }
  }
  return 1;
}

int equalCipherBatch(CipherBatch *c1, CipherBatch *c2) {
  if (equalVector(c1->u, c2->u) && (c1->v == c2->v) && (c1->numBits == c2->numBits)) {
    return 1;
  }
  return 0;
}

FlatCipherBatch serializeCipherBatch(CipherBatch *cb) {
  FlatCipherBatch fcb;
  fcb.u_dim = cb->u->dim;
  for (int i = 0; i < fcb.u_dim; i++) {
    fcb.u_data[i] = cb->u->data[i];
  }

  for (int i = 0; i < cb->numBits; i++) {
    fcb.v[i] = cb->v[i];
  }

  fcb.numBits = cb->numBits;
  return fcb;
}

CipherBatch *deserializeCipherBatch(FlatCipherBatch *fcb) {
  CipherBatch *cb = malloc(sizeof(CipherBatch));

  cb->u = makeEmptyVector(fcb->u_dim);
  for (int i = 0; i < fcb->u_dim; i++) {
    cb->u->data[i] = fcb->u_data[i];
  }

  cb->v = malloc(fcb->numBits * sizeof(int));
  for (int i = 0; i < fcb->numBits; i++) {
    cb->v[i] = fcb->v[i];
  }

  cb->numBits = fcb->numBits;
  return cb;
}

void freeCipherBatch2(CipherBatch* cb) {
  if (!cb) return;
  free(cb->u->data);
  free(cb->u);
  free(cb->v);
  free(cb);
}

void serialisationTest(char * str) {
  numTests++;
  int correct = 0;
  for (int i = 0; i < 5; i++) {
    Secret s = genSecret(20);
    Matrix *A = genPublicMatrix(20, 20);
    keyPair *pair = genKeyPair(A, s); // (A, b)
    CipherBatch *cipher = encryptBatch(str, pair);
    uint16_t *binary = serializeBatch(cipher);
    printf("\ncipher\n");
    printCipherBatch(cipher);
    CipherBatch *cipher2 = deserializeBatch(binary);
    printf("\ncipher2\n");
    printCipherBatch(cipher2);
    if (equalCipherBatch(cipher, cipher2)) {
      correct++;
    }
    // freeCipherBatch(cipher);
    // freeCipherBatch(cipher2);
    // freeKeyPair(pair);
    // freeMatrix(A);
    // freeVector(s);
  }
  if (correct == 5) {
    passed++;
    printf("OK: serialisation\n");
  } else {
    failed++;
    printf("FAILED: serialisation\n");
  }
}


void summary(void) {
  printf("\n--------------------------------\n");
  printf("Number of tests: %d\n", numTests);
  printf("Passed: %d\n", passed);
  printf("Failed: %d\n", failed);
}

void printCipher(Cipher *cipher) {
  printf("u = ");
  printVector(cipher->u);
  printf(", v = %d\n", cipher->v);
}

void printCipherStr(Cipher ***cipher) {
  for (int i = 0; cipher[i] != NULL; i++) {
    printf("Char %d:\n", i);
    for (int j = 0; j < 8; j++) {
      printf("  Bit %d: ", j);
      printCipher(cipher[i][j]);
    }
    printf("\n");
  }
}

// int main() {
//
//   srand(time(NULL));
//   dotTest();
//   addTest();
//   subTest();
//   vecModTest();
//   matrixModTest();
//   transposeDimTest();
//   transposeTest();
//   encryptingBit1Test();
//   encryptingBit0Test();
//   summary();
//
//   clock_t start = clock();
//   Secret s = genSecret(256);
//   Matrix *A = genPublicMatrix(256, 256);
//   keyPair *pair = genKeyPair(A, s); // (A, b)
//   // Cipher **cipher = encryptChar('H', pair);
//   // char result = decryptChar(cipher, s);
//   // printf("Char: %c\n\n", result);
//
//   Cipher ***ciph = encryptStr("Hello, my name is Anish!", pair);
//   //printCipherStr(ciph);
//   char *res = decryptStr(ciph, s);
//   printf("Word: %s\n\n", res);
//   free(res);
//   clock_t end = clock();
//
//   double cpu_time_used = ((double) (end - start)) / CLOCKS_PER_SEC;
//   printf("Time taken: %f seconds\n", cpu_time_used);
//
//   clock_t start2 = clock();
//
//   CipherBatch *cipher = encryptBatch("Hello, my name is Anish!", pair);
//   char *result = decryptBatch(cipher, s);
//   printf("Word 2: %s\n\n", result);
//
//   clock_t end2 = clock();
//   double time2 = ((double) (end2 - start2)) / CLOCKS_PER_SEC;
//   printf("Time taken: %f seconds\n", time2);
//   freeCipherStr(ciph);
//   freeKeyPair(pair);
//   freeVector(s);
//   freeMatrix(A);
// }
//
// int main() {
//   // clock_t start = clock();
//   // Secret s = genSecret(256);
//   // Matrix *A = genPublicMatrix(256, 256);
//   // keyPair *pair = genKeyPair(A, s); // (A, b)
//   //
//   // Cipher ***ciph = encryptStr("bleh bleh nleh hello and whatnot", pair);
//   // char *res = decryptStr(ciph, s);
//   // printf("Word: %s\n\n", res);
//   // free(res);
//   // clock_t end = clock();
//   //
//   // double cpu_time_used = ((double) (end - start)) / CLOCKS_PER_SEC;
//   // printf("Time taken: %f seconds\n", cpu_time_used);
//   //
//   // freeCipherStr(ciph);
//   // freeKeyPair(pair);
//   // freeVector(s);
//   // freeMatrix(A);
//
//   clock_t start2 = clock();
//   Secret s2 = genSecret(256);
//   Matrix *A2 = genPublicMatrix(256, 256);
//   keyPair *pair2 = genKeyPair(A2, s2); // (A, b)
//   // CipherBatch *cipher = encryptBatch("asgdtfhyjugkjhytgrf", pair2);
//   // char *result = decryptBatch(cipher, s2);
//   // printf("Word: %s\n", result);
//
//   uint16_t sizelist = 1025;
//   uint16_t numbers[sizelist];
//
//   for (uint16_t i = 0; i < sizelist; i++) {
//     numbers[i] = i;
//     printf("%d ", i);
//   }
//   printf("\n");
//
//   CipherBatch **batches = encrypt16(numbers, pair2, sizelist);
//   uint16_t **ress = decrypt16(batches, s2, sizelist);
//
//   for (uint16_t i = 0; i < sizelist; i++) {
//     printf("%d ", *ress[i]);
//   }
//   printf("\n");
//
//   clock_t end2 = clock();
//   double time2 = ((double) (end2 - start2)) / CLOCKS_PER_SEC;
//   printf("\nTime taken: %f seconds\n", time2);
//   freeKeyPair(pair2);
// }