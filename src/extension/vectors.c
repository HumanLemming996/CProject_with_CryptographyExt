
#include "vectors.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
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
  Vector *v = makeEmptyVector(v1->dim);
  for (int i = 0; i < v1->dim; i++) {
    v->data[i] = v1->data[i] + v2->data[i];
  }
  return v;
}

int dotProduct(Vector *v1, Vector *v2) {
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
    new->columns[i] = makeEmptyVector(row);
  }
  return new;
}

void freeMatrix(Matrix *m) {
  for (int i = 0; i < m->ncols; i++) {
    freeVector(m->columns[i]);
  }
  free(m);
}

void matrixMod(Matrix *m, int q) {
  for (int i = 0; m->ncols; i++) {
    m->columns[i] = vectorMod(m->columns[i], q);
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

CipherBatch *encryptBatch(char *str, keyPair *pair) {
  CipherBatch *batch = malloc(sizeof(CipherBatch));
  assert(batch != NULL);

  int totalBits = strlen(str) * 8;
  batch->numBits = totalBits > BATCHSIZE ? BATCHSIZE : totalBits;

  Vector *mask = genMask(pair->A->ncols);
  batch->u = multMatVec(pair->A, mask);
  batch->v_array = calloc(batch->numBits, sizeof(int));
  assert(batch->v_array != NULL);

  int bx = dotProduct(pair->b, mask);

  for (int i =0; i < batch->numBits; i++) {
    uint8_t bit = (str[i /8] >> (i % 8)) & 1;
    // int bx = dotProduct(pair->b, mask);
    batch->v_array[i] = bx + bit * (q / 2);
  }

  freeVector(mask);
  return batch;
}

char *decryptBatch(CipherBatch *batch, Secret s) {
  int byteCount = (batch->numBits + 7) / 8;
  char *output = calloc(byteCount + 1, sizeof(char));
  assert(output != NULL);

  int su = dotProduct(s, batch->u);

  for (int i = 0; i < batch->numBits; i++) {
    int c = batch->v_array[i] - su;
    uint8_t bit = (q / 4 > c) ? 0 : 1;
    output[i / 8] |= bit << (i % 8); // might be 7 here
  }

  return output;
}

void freeCipherBatch(CipherBatch *cb) {
  freeVector(cb->u);
  free(cb->v_array);
  free(cb);
}