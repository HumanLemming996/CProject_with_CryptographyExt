//
// Created by anish on 12/06/2025.
//

#include "vectors.h"

// Initialise n dimension 0-vector
Vector *createEmptyVector(int dimension) {
  Vector *new = malloc(Vector);
  assert(new != NULL);
  new->dim = dimension;
  new->data = calloc(new->dim, sizeof(int));
  assert(new->data != NULL);
  return new;
}

void freeVector(Vector *vec) {
  free(new->data);
  free(new);
}
