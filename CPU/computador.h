#ifndef COMPUTADOR_H
#define COMPUTADOR_H
#include <stdbool.h>
#include "cpu.h"

/* Computador completo: CPU + MMU/cache + barramento + RAM/VRAM + perifericos */
extern bool computador_usar_cache;

void computador_reset(CPU *cpu);                  /* reinicia todos os blocos */
void computador_estatisticas(const CPU *cpu);     /* barramento, cache e pipeline */
#endif
