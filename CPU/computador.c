#include <stdio.h>
#include <inttypes.h>
#include "computador.h"
#include "barramento.h"
#include "ram.h"
#include "cache.h"
#include "perifericos.h"
#include "pipeline.h"

bool computador_usar_cache=true;

void computador_reset(CPU *c){
    barramento_reset();
    ram_limpar();
    cache_reset(computador_usar_cache);
    perifericos_reset();
    pipeline_reset();
    cpu_inicializar(c);
}

void computador_estatisticas(const CPU *c){
    printf("\n--- BARRAMENTO ---\nleituras=%" PRIu64 " | escritas=%" PRIu64 " | erros=%" PRIu64
           " | ultimo endereco=0x%08X | ultimo dado=0x%08X | ultimo controle=%s\n",
           barramento.leituras,barramento.escritas,barramento.erros,barramento.endereco,barramento.dados,
           barramento.controle==1u?"LEITURA":(barramento.controle==2u?"ESCRITA":"-"));
    cache_mostrar_estatisticas();
    pipeline_relatorio();
    printf("\nInstrucoes executadas: %" PRIu64 " | interrupcoes atendidas: %u\n",c->instrucoes_executadas,c->interrupcoes_atendidas);
}
