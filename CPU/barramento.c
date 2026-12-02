#include <string.h>
#include "barramento.h"
#include "ram.h"
#include "perifericos.h"

Barramento barramento;

void barramento_reset(void){ memset(&barramento,0,sizeof barramento); }

const char *barramento_regiao(uint32_t e){
    if(e<=RAM_FIM) return "RAM";
    if(e>=VRAM_INICIO && e<=VRAM_FIM) return "VRAM";
    if(e>=RESERVADO_INICIO && e<=RESERVADO_FIM) return "RESERVADO";
    if(e>=ES_INICIO && e<=ES_FIM) return "E/S";
    return "FORA DO MAPA";
}

/* Decodificador de enderecos: escolhe qual bloco responde ao endereco colocado no barramento.
   A RAM/VRAM coloca o valor no barramento de dados (leitura) ou grava o valor que esta nele (escrita). */
static bool despachar(void){
    uint32_t e=barramento.endereco;
    bool escrita=(barramento.controle&CTRL_ESCRITA)!=0;
    if((e&3u)!=0) return false;                                   /* somente palavras alinhadas */
    if(e<=VRAM_FIM)                                               /* RAM principal e VRAM */
        return escrita?ram_escrever(e,barramento.dados):ram_ler(e,&barramento.dados);
    if(e>=ES_INICIO && e<=ES_FIM)                                 /* perifericos mapeados */
        return escrita?perifericos_escrever(e,barramento.dados):perifericos_ler(e,&barramento.dados);
    return false;                                                 /* area reservada ou fora do mapa */
}

bool barramento_ler(uint32_t e,uint32_t *v){
    barramento.endereco=e; barramento.controle=CTRL_LEITURA; barramento.leituras++;
    bool ok=despachar();
    if(ok) *v=barramento.dados; else barramento.erros++;
    return ok;
}

bool barramento_escrever(uint32_t e,uint32_t v){
    barramento.endereco=e; barramento.dados=v; barramento.controle=CTRL_ESCRITA; barramento.escritas++;
    bool ok=despachar();
    if(!ok) barramento.erros++;
    return ok;
}

void barramento_pedir_interrupcao(uint32_t origem){ barramento.irq=true; barramento.irq_origem=origem; }
void barramento_limpar_interrupcao(void){ barramento.irq=false; }
