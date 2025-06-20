#include "testVectors.h"
#include "vectors.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <time.h>
#include <string.h>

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
    freeCipherBatch(cipher);
    freeCipherBatch(cipher2);
    freeKeyPair(pair);
    freeMatrix(A);
    freeVector(s);
  }
  if (correct == 5) {
    passed++;
    printf("OK: serialisation\n");
  } else {
    failed++;
    printf("FAILED: serialisation\n");
  }
}

void encryptBatchTest(char *str) {
  numTests++;
  int correct = 0;
  for (int i = 0; i < 5; i++) {
    Secret s = genSecret(20);
    Matrix *A = genPublicMatrix(20, 20);
    keyPair *pair = genKeyPair(A, s);
    CipherBatch *cipher = encryptBatch(str, pair);
    char *res = decryptBatch(cipher, s);
    if (strcmp(str, res) == 0) {
      correct++;
    }
  }
  if (correct == 5) {
    passed++;
    printf("OK: encryptBatch\n");
  } else {
    failed++;
    printf("FAILED: encryptBatch\n");
  }
}

void summary(void) {
  printf("\n--------------------------------\n");
  printf("Number of tests: %d\n", numTests);
  printf("Passed: %d\n", passed);
  printf("Failed: %d\n", failed);
}

int main() {
  srand(time(NULL));
  dotTest();
  addTest();
  subTest();
  vecModTest();
  matrixModTest();
  transposeDimTest();
  transposeTest();
  encryptingBit1Test();
  encryptingBit0Test();
  encryptBatchTest("test");

  summary();
  clock_t start = clock();
  Secret s = genSecret(256);
  Matrix *A = genPublicMatrix(256, 256);
  keyPair *pair = genKeyPair(A, s); // (A, b)
  // Cipher **cipher = encryptChar('H', pair);
  // char result = decryptChar(cipher, s);
  // printf("Char: %c\n\n", result);

  Cipher ***ciph = encryptStr("Hello, my name is Anish!", pair);
  //printCipherStr(ciph);
  char *res = decryptStr(ciph, s);
  printf("Word: %s\n\n", res);
  free(res);
  clock_t end = clock();

  double cpu_time_used = ((double) (end - start)) / CLOCKS_PER_SEC;
  printf("Time taken: %f seconds\n", cpu_time_used);

  clock_t start2 = clock();

  CipherBatch *cipher = encryptBatch("Hello, my name is Anish!", pair);
  char *result = decryptBatch(cipher, s);
  printf("Word 2: %s\n\n", result);

  clock_t end2 = clock();
  double time2 = ((double) (end2 - start2)) / CLOCKS_PER_SEC;
  printf("Time taken: %f seconds\n", time2);
  freeCipherStr(ciph);
  freeVector(s);
  freeMatrix(A);
}
