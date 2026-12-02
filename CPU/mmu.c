#include "mmu.h"
#include "cache.h"
#include "barramento.h"

/* MMU (controle de memoria): decide se o acesso passa pela cache.
   - RAM principal: cacheada (associativa por conjunto, 4 vias, substituicao LRU).
   - VRAM e E/S mapeada: acesso direto ao barramento (nao cacheaveis).
   - Escrita: write-through sem alocacao, entao a RAM fica sempre atualizada. */
bool mmu_ler(uint32_t e,uint32_t *v){
    if(!cache.habilitada || e>RAM_FIM || (e&3u)!=0) return barramento_ler(e,v);

    LinhaCache *l=cache_procurar(e);
    if(l){ cache.acertos++; *v=l->dados[(e>>2)&3u]; return true; }

    cache.faltas++;                                     /* falta: traz o bloco inteiro pelo barramento */
    l=cache_escolher_vitima(e);
    l->valida=false;
    uint32_t base=e&~15u;
    for(uint32_t k=0;k<CACHE_PALAVRAS_BLOCO;k++)
        if(!barramento_ler(base+k*4u,&l->dados[k])) return false;
    cache_instalar(l,e);
    *v=l->dados[(e>>2)&3u];
    return true;
}

bool mmu_escrever(uint32_t e,uint32_t v){
    if(cache.habilitada && e<=RAM_FIM && (e&3u)==0){
        LinhaCache *l=cache_procurar(e);
        if(l) l->dados[(e>>2)&3u]=v;                    /* mantem a copia da cache coerente */
    }
    return barramento_escrever(e,v);                    /* write-through */
}
