#include <string.h>
#include "ram.h"
#include "barramento.h"

#define TOTAL_PALAVRAS ((VRAM_FIM+1u)/4u)   /* 576 KiB = 147456 palavras */

static uint32_t memoria[TOTAL_PALAVRAS];    /* cada linha da matriz = 1 palavra de 32 bits */

void ram_limpar(void){ memset(memoria,0,sizeof memoria); }

bool ram_ler(uint32_t e,uint32_t *v){
    if(e>VRAM_FIM || (e&3u)!=0) return false;
    *v=memoria[e>>2];
    return true;
}

bool ram_escrever(uint32_t e,uint32_t v){
    if(e>VRAM_FIM || (e&3u)!=0) return false;
    memoria[e>>2]=v;
    return true;
}
