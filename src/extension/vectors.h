
#ifndef VECTORS_H
#define VECTORS_H

typedef struct {
  int *data; // array of size dimension.
  int dim;
} Vector; // Column Vector

typedef struct {
  Vector **columns; // 3rd row 2nd col - Matrix.columns[2]->data[3]
  int nrows; // dim of each Vectors
  int ncols; // num of Vectors
} Matrix;

typedef struct {
  Vector *u;
  int *v_array;
  int numBits;
} CipherBatch;

// pure vector funcs
Vector *makeEmptyVector(int dimension);
void freeVector(Vector *vec);
void setVector(Vector *vect, int *data);
Vector *addVectors(Vector *v1, Vector *v2);
int dotProduct(Vector *v1, Vector *v2);
void applyVect(Vector *v, void (*f)(int));
Vector *transformCopy(Vector *v, int (*f)(int));
Vector *scalarMult(int scalar, Vector *v);
void printVector(Vector *v);
Vector *subVectors(Vector *v1, Vector *v2);
void vectorMod(Vector *v, int q)void vectorMod(Vector *v, int q);
Vector *genRandomVector(int dim);
Vector *genNoiseVector(int dim)

// pure matrix funcs
Matrix *createMatrix(int row, int column);
void freeMatrix(Matrix *m);
void matrixMod(Matrix *m, int q);
void printMatrix(Matrix *m);

Vector *multMatVec(Matrix *m, Vector *v)

#endif //VECTORS_H
