#ifndef DEPURADOR_H
#define DEPURADOR_H
#include "cpu.h"

/* Modo interativo: executar passo a passo, breakpoints, ver/alterar registradores,
   memoria e instrucoes carregadas, ver a VRAM, simular teclas e interrupcoes. */
void depurador_executar(CPU *cpu);
#endif
