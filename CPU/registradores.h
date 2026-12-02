#ifndef REGISTRADORES_H
#define REGISTRADORES_H
#include "cpu.h"

uint32_t registrador_ler(const CPU *cpu, uint8_t indice);
void registrador_escrever(CPU *cpu, uint8_t indice, uint32_t valor);
void registradores_limpar(CPU *cpu);
#endif
