# Compila el interprete de partidas de Halo 4 con Flex (Lex) y Bison (Yacc).
CC      = gcc
CFLAGS  = -std=c11 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -O2
LDLIBS  = -lm
SRC     = src
BUILD   = build
FUENTES = $(BUILD)/spartan.tab.c $(BUILD)/lex.yy.c $(SRC)/ast.c $(SRC)/partida.c

spartan: $(FUENTES) $(SRC)/spartan.h
	$(CC) $(CFLAGS) $(LDFLAGS) -I$(SRC) -I$(BUILD) -o $@ $(FUENTES) $(LDLIBS)

$(BUILD)/spartan.tab.c: $(SRC)/spartan.y
	mkdir -p $(BUILD)
	bison -d -Wall -o $@ $<

$(BUILD)/lex.yy.c: $(SRC)/spartan.l $(BUILD)/spartan.tab.c
	flex -o $@ $<

test: spartan
	sh tests/probar.sh

clean:
	rm -rf $(BUILD) spartan

.PHONY: test clean
