#include <stdio.h>
#include <string.h>
#include <inttypes.h>
#include "pipeline.h"
#include "decodificador.h"

Pipeline pipeline;

void pipeline_reset(void){ memset(&pipeline,0,sizeof pipeline); }

static bool usa_rs1(const Instrucao *i){
    return i->formato==FORMATO_R || i->formato==FORMATO_S || i->formato==FORMATO_B ||
           (i->formato==FORMATO_I && i->controle.reg_write);
}
static bool usa_rs2(const Instrucao *i){ return i->formato==FORMATO_R || i->formato==FORMATO_S || i->formato==FORMATO_B; }

void pipeline_registrar(const Instrucao *i,bool tomado){
    const Instrucao *a=&pipeline.anterior;
    pipeline.instrucoes++;
    /* hazard de dados load-use: o valor so existe apos MEM, mesmo com adiantamento */
    if(pipeline.tem_anterior && a->controle.mem_read && a->rd!=0 &&
       ((usa_rs1(i) && i->rs1==a->rd) || (usa_rs2(i) && i->rs2==a->rd)))
        pipeline.bolhas_load_use++;
    /* hazard de controle: desvio tomado descarta as 2 instrucoes buscadas depois dele */
    if(tomado) pipeline.descartes_desvio+=2;
    pipeline.anterior=*i; pipeline.tem_anterior=true;
    memmove(&pipeline.janela[1],&pipeline.janela[0],sizeof(Instrucao)*(PIPELINE_ESTAGIOS-1));
    pipeline.janela[0]=*i;
}

uint64_t pipeline_ciclos(void){
    if(pipeline.instrucoes==0) return 0;
    return pipeline.instrucoes+(PIPELINE_ESTAGIOS-1)+pipeline.bolhas_load_use+pipeline.descartes_desvio;
}

void pipeline_relatorio(void){
    uint64_t n=pipeline.instrucoes, ciclos=pipeline_ciclos();
    if(n==0){ printf("Pipeline: nenhuma instrucao executada.\n"); return; }
    double t_unico=(double)n*TEMPO_CICLO_UNICO_PS/1000.0, t_pipe=(double)ciclos*TEMPO_ESTAGIO_PS/1000.0;
    printf("\n--- PIPELINE DE 5 ESTAGIOS (modelo de temporizacao) ---\n");
    printf("instrucoes=%" PRIu64 " | ciclos=%" PRIu64 " | CPI=%.3f | bolhas load-use=%" PRIu64 " | ciclos descartados por desvio=%" PRIu64 "\n",
           n,ciclos,(double)ciclos/(double)n,pipeline.bolhas_load_use,pipeline.descartes_desvio);
    printf("ciclo unico: %" PRIu64 " ciclos x %d ps = %.1f ns\n",n,TEMPO_CICLO_UNICO_PS,t_unico);
    printf("pipeline   : %" PRIu64 " ciclos x %d ps = %.1f ns\n",ciclos,TEMPO_ESTAGIO_PS,t_pipe);
    printf("ganho de velocidade (speedup) = %.2fx\n",t_unico/t_pipe);
}

void pipeline_mostrar_estagios(void){
    static const char *nomes[PIPELINE_ESTAGIOS]={"IF ","ID ","EX ","MEM","WB "};
    printf("Estagios (pipeline ideal, instrucao mais recente em IF):\n");
    for(int e=0;e<PIPELINE_ESTAGIOS;e++){
        const Instrucao *i=&pipeline.janela[e]; char txt[64]="-";
        if(i->nome) desmontar(i,txt,sizeof txt);
        printf("  %s | %s\n",nomes[e],txt);
    }
}
