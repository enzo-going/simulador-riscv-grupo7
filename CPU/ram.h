#ifndef RAM_H
#define RAM_H
#include <stdint.h>
#include <stdbool.h>

/* Memoria organizada como uma matriz de palavras de 32 bits (32 colunas por linha).
   Cobre a RAM principal (0x00000-0x7FFFF) e a VRAM (0x80000-0x8FFFF); o enderecamento e em bytes. */
void ram_limpar(void);
bool ram_ler(uint32_t endereco, uint32_t *valor);
bool ram_escrever(uint32_t endereco, uint32_t valor);
#endif
