CC      ?= gcc
CFLAGS  ?= -std=c17 -g\
	-D_POSIX_SOURCE -D_DEFAULT_SOURCE\
	-Wall -Werror -pedantic

EMULATOR_SRC = emulator/emulate.c\
	emulator/execute_funcs.c\
	emulator/decode_funcs.c\
	emulator/io_funcs.c\
	emulator/utility_funcs.c

EMULATOR_OBJ = $(EMULATOR_SRC:.c=.o)

INCLUDES = -Iemulator

.SUFFIXES: .c .o

.PHONY: all clean

all: emulate

emulate: $(EMULATOR_OBJ)
	$(CC) $(CFLAGS) $(EMULATOR_OBJ) -o emulate

%.o: %.c
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

clean:
	$(RM) *.o assemble emulate
	
