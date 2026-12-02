#include "registradores.h"

uint32_t registrador_ler(const CPU *cpu, uint8_t indice) { return indice < NUM_REGISTRADORES ? (indice == 0 ? 0u : cpu->registradores[indice]) : 0u; }

void registrador_escrever(CPU *cpu, uint8_t indice, uint32_t valor) { if (indice > 0 && indice < NUM_REGISTRADORES) cpu->registradores[indice] = valor; }

void registradores_limpar(CPU *cpu) { for (int i=0;i<NUM_REGISTRADORES;i++) cpu->registradores[i]=0; }
