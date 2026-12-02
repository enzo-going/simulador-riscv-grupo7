#ifndef DECODIFICADOR_H
#define DECODIFICADOR_H
#include <stddef.h>
#include "cpu.h"

bool decodificar(uint32_t bruto, Instrucao *inst);
void desmontar(const Instrucao *inst, char *texto, size_t tamanho);
#endif
