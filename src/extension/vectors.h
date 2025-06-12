//
// Created by anish on 12/06/2025.
//

#ifndef VECTORS_H
#define VECTORS_H

typedef struct {
  int *data; // array of size dimension.
  int dim;
} Vector;

Vector *createEmptyVector(int dimension);
void freeVector(Vector *vec);



#endif //VECTORS_H
