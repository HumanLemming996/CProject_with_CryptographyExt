#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "definitions.h"
#include "utility_funcs.h"
#include "parse_funcs.h"
#include "encode_funcs.h"

// Potentially move these into a struct that can be passed into each function
label_t labels[MAX_LABELS];
int label_count = 0;
instruction_t instructions[MAX_INSTRUCTIONS];
int instruction_count = 0;
uint32_t curr_address = 0;

void addLabel(char *name, uint32_t address) {
  strcpy(labels[label_count].name, name);
  labels[label_count].address = address;
  label_count++;
}

void firstPass (FILE *input_file) {
  char line[MAX_LINE_LEN];
  int line_number = 0;
  int current_address = 0;

  while (fgets(line, sizeof(line), input_file)) {
    line_number++;
    removeWhitespace(line);

    if (strlen(line) == 0) {
      continue;
    }

    char *colon_pos = strchr(line, ':');
    if (colon_pos) {
      *colon_pos = '\0';
      addLabel(line, current_address);

      char *label_instr = skipWhitespace(line);
      if (strlen(label_instr) > 0) {
        instruction_t instr;
        instr.line_num = line_number;
        instr.address = current_address;
        parseInstruction(label_instr, &instr);
        instructions[instruction_count] = instr;
        instruction_count++;
        current_address += 4;
      }
    } else {
      instruction_t instr;
      instr.line_num = line_number;
      instr.address = current_address;
      parseInstruction(line, &instr);
      instructions[instruction_count] = instr;
      instruction_count++;
      current_address += 4;
    }
  }
}

void secondPass(FILE *output_file) {
  for (int i = 0; i < instruction_count; i++) {
    uint32_t encoded_instruction = encode(&instructions[i]);
    //Write to file using fwrite
  }
  //Add a printf to make debugging easier?
}

int main(int argc, char **argv) {
  FILE *input_file = fopen("C:/Users/kushm/Documents/Uni/PPTs/C Project/armv8_testsuite/test/test_cases/generated/add/add0.s", "r");
  // FILE *input_file = fopen(argv[1], "r");
  firstPass(input_file);

  // FILE *output_file = fopen(argv[2], "wb");
  // secondPass(output_file);
  // fclose(input_file);
  // fclose(output_file);

  printf("Done");
  return EXIT_SUCCESS;
}

