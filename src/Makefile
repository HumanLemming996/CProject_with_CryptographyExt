CC      ?= gcc
CFLAGS  ?= -std=c17 -g\
	-D_POSIX_SOURCE -D_DEFAULT_SOURCE\
	-Wall -Werror -pedantic

EMULATOR_SRC = emulator/emulate.c\
	emulator/execute_funcs.c\
	emulator/decode_funcs.c\
	emulator/io_funcs.c\
	emulator/utility_funcs.c

ASSEMBLER_SRC = assembler/assemble.c\
	assembler/encode_funcs.c\
	assembler/parse_funcs.c\
	assembler/utility_funcs.c

EMULATOR_OBJ = $(EMULATOR_SRC:.c=.o)

ASSEMBLER_OBJ = $(ASSEMBLER_SRC:.c=.o)

INCLUDES = -Iemulator -Iassembler

.SUFFIXES: .c .o

.PHONY: all clean

all: emulate assembler

emulate: $(EMULATOR_OBJ)
	$(CC) $(CFLAGS) $(EMULATOR_OBJ) -o emulate

assembler: $(ASSEMBLER_OBJ)
	$(CC) $(CFLAGS) $(ASSEMBLER_OBJ) -o assembler

%.o: %.c
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

clean:
	$(RM) emulator/*.o assembler/*.o emulate assemble
	
