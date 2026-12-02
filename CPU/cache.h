#ifndef CACHE_H
#define CACHE_H
#include <stdint.h>
#include <stdbool.h>

/* Cache de 256 linhas entre a CPU e o barramento do sistema.
   Mapeamento associativo por conjunto: 64 conjuntos x 4 vias, bloco de 16 bytes (4 palavras).
   Endereco: tag = bits 31..10 | conjunto = bits 9..4 | palavra = bits 3..2 */
#define CACHE_LINHAS          256
#define CACHE_VIAS            4
#define CACHE_CONJUNTOS       (CACHE_LINHAS/CACHE_VIAS)
#define CACHE_PALAVRAS_BLOCO  4

typedef struct {
    bool valida;
    uint32_t tag;
    uint32_t dados[CACHE_PALAVRAS_BLOCO];
    uint64_t ultimo_uso;      /* para a politica LRU */
} LinhaCache;

typedef struct {
    LinhaCache conjuntos[CACHE_CONJUNTOS][CACHE_VIAS];
    bool habilitada;
    uint64_t acertos, faltas, substituicoes, relogio;
} Cache;

extern Cache cache;

void cache_reset(bool habilitada);
LinhaCache *cache_procurar(uint32_t endereco);
LinhaCache *cache_escolher_vitima(uint32_t endereco);
void cache_instalar(LinhaCache *linha, uint32_t endereco);
void cache_mostrar_estatisticas(void);
#endif
