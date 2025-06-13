
#include "vectors.h"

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
  assert(v != NULL);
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
  assert(new != NULL);
  for (int i=0; i < v->dim; i++) {
    new->data[i] = f(v->data[i]);
  }
  return new;
}

Vector *scalarMult(int scalar, Vector *v) {
  Vector *new = makeEmptyVector(v->dim);
  assert(new != NULL);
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
    v->data[i] = v->data[i] % q;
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
    assert(new->columns[i] != NULL);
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