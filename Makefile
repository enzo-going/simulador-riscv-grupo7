# Simulador RISC-V RV32I - Grupo 7 (MAX)
# Uso: make            (compila)
#      make testes     (compila e executa os testes automaticos)
#      make demo       (executa o programa de teste completo)
CC      = gcc
CFLAGS  = -std=c11 -Wall -Wextra -O2
FONTES  = $(wildcard CPU/*.c) $(wildcard CPU/instrucoes/*.c) $(wildcard CPU/testes/*.c)
HEADERS = $(wildcard CPU/*.h) $(wildcard CPU/instrucoes/*.h) $(wildcard CPU/testes/*.h)

ifeq ($(OS),Windows_NT)
  EXE = CPU/main.exe
else
  EXE = CPU/main
endif

all: $(EXE)

$(EXE): $(FONTES) $(HEADERS)
	$(CC) $(CFLAGS) $(FONTES) -o $(EXE)

testes: $(EXE)
	./$(EXE) --testes

demo: $(EXE)
	./$(EXE) --demo

bench: $(EXE)
	./$(EXE) --bench

clean:
	rm -f $(EXE)

.PHONY: all testes demo bench clean
