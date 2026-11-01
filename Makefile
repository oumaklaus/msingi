CC ?= cc
CFLAGS ?= -std=gnu11 -O2 -Wall -Wextra
FASM ?= fasm

SOURCES = main.c ds_impl.c token.c lexer.c parser.c semantic.c codegen.c
HEADERS = token.h lexer.h ast.h parser.h semantic.h codegen.h ds.h

.PHONY: all run test clean

all: compiler

compiler: $(SOURCES) $(HEADERS)
	$(CC) $(CFLAGS) $(SOURCES) -o compiler

program.asm: compiler program.msingi linux.inc utils.inc
	./compiler < program.msingi > program.asm

program: program.asm
	$(FASM) program.asm

run: program
	./program

test:
	bash tests/run_tests.sh

clean:
	rm -f compiler program program.asm
