#include <stdio.h>
#include <string.h>
#include <inttypes.h>
#include "cache.h"

Cache cache;

static uint32_t cache_conjunto(uint32_t e){ return (e>>4)&(CACHE_CONJUNTOS-1u); }   /* bits 9..4 */
static uint32_t cache_tag(uint32_t e){ return e>>10; }                              /* bits 31..10 */

void cache_reset(bool habilitada){ memset(&cache,0,sizeof cache); cache.habilitada=habilitada; }

LinhaCache *cache_procurar(uint32_t e){
    LinhaCache *conj=cache.conjuntos[cache_conjunto(e)];
    for(int v=0;v<CACHE_VIAS;v++)
        if(conj[v].valida && conj[v].tag==cache_tag(e)){ conj[v].ultimo_uso=++cache.relogio; return &conj[v]; }
    return NULL;
}

/* Politica de substituicao LRU: usa uma via livre ou a usada ha mais tempo */
LinhaCache *cache_escolher_vitima(uint32_t e){
    LinhaCache *conj=cache.conjuntos[cache_conjunto(e)], *vitima=&conj[0];
    for(int v=0;v<CACHE_VIAS;v++){
        if(!conj[v].valida) return &conj[v];
        if(conj[v].ultimo_uso<vitima->ultimo_uso) vitima=&conj[v];
    }
    cache.substituicoes++;
    return vitima;
}

void cache_instalar(LinhaCache *l,uint32_t e){ l->valida=true; l->tag=cache_tag(e); l->ultimo_uso=++cache.relogio; }

void cache_mostrar_estatisticas(void){
    uint64_t total=cache.acertos+cache.faltas;
    printf("\n--- CACHE: %d linhas (%d conjuntos x %d vias), bloco de %d bytes, LRU, write-through ---\n",
           CACHE_LINHAS,CACHE_CONJUNTOS,CACHE_VIAS,CACHE_PALAVRAS_BLOCO*4);
    if(!cache.habilitada){ printf("Cache desligada: todo acesso vai direto ao barramento.\n"); return; }
    printf("acertos=%" PRIu64 " | faltas=%" PRIu64 " | substituicoes=%" PRIu64 " | taxa de acerto=%.2f%%\n",
           cache.acertos,cache.faltas,cache.substituicoes,total?100.0*(double)cache.acertos/(double)total:0.0);
}
