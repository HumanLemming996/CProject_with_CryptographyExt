#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "definitions.h"
#include "utility_funcs.h"
#include "parse_funcs.h"
#include "encode_funcs.h"


label_t labels[MAX_LABELS];
int label_count = 0;
instruction_t instructions[MAX_INSTRUCTIONS];
int instruction_count = 0;
uint32_t curr_address = 0;

/*
 * Saves label name and address where it was found to labels array
 */
void addLabel(char *name, uint32_t address) {
  strcpy(labels[label_count].name, name);
  labels[label_count].address = address;
  label_count++;
}

/*
 * Gets a single line from the source file
 * Checks if line contains colon, if so it is a label and executes label logic
 * Otherwise parses the instruction and save mnemonic and opernads in struct
 * which is then saved in instructions array
 */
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

/*
 * Iterate over instructions array and encodes each instruction using information from struct
 * Writes encoded binary instruction to the output file
 */
void secondPass(FILE *output_file) {
  for (int i = 0; i < instruction_count; i++) {
    uint32_t encoded_instruction = encode(&instructions[i]);
    fwrite(&encoded_instruction, sizeof(uint32_t), 1, output_file);
  }
}

int main(int argc, char **argv) {
  FILE *input_file = fopen(argv[1], "r");
  firstPass(input_file);

  FILE *output_file = fopen(argv[2], "wb");
  secondPass(output_file);
  
  fclose(input_file);
  fclose(output_file);

  return EXIT_SUCCESS;
}
