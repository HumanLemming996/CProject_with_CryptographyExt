
#ifndef VECTORS_H
#define VECTORS_H

typedef struct {
  int *data; // array of size dimension.
  int dim;
} Vector;

Vector *makeEmptyVector(int dimension);
void freeVector(Vector *vec);
void setVector(Vector *vect, int *data);
Vector *addVectors(Vector *v1, Vector *v2);
int dotProduct(Vector *v1, Vector *v2);
void applyVect(Vector *v, void (*f)(int));
Vector *transformCopy(Vector *v, int (*f)(int));
Vector *scalarMult(int scalar, Vector *v);
void printVector(Vector *v);



#endif //VECTORS_H
