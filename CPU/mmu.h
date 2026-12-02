#ifndef MMU_H
#define MMU_H
#include <stdint.h>
#include <stdbool.h>

/* MMU: modulo de controle de memoria entre a CPU e o barramento (usa a cache) */
bool mmu_ler(uint32_t endereco, uint32_t *valor);
bool mmu_escrever(uint32_t endereco, uint32_t valor);
#endif
