#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <inttypes.h>
#include <time.h>
#include "cpu.h"
#include "barramento.h"
#include "ram.h"
#include "cache.h"
#include "perifericos.h"
#include "pipeline.h"
#include "computador.h"
#include "programa.h"
#include "depurador.h"
#include "testes/testes.h"

#define LIMITE_EXECUCAO 50000000u
#define TAMANHO_BENCH   400u

static CPU cpu;

static uint32_t palavra(uint32_t e){ uint32_t v=0; ram_ler(e,&v); return v; }

/* 1 - programa original do grupo, agora carregado na RAM e buscado pelo barramento */
static void demonstracao_basica(void){
    computador_reset(&cpu); programa_carregar_demo_basica();
    printf("\n=== DEMONSTRACAO BASICA (programa na RAM em 0x00000, busca pelo barramento) ===\n");
    for(uint32_t n=0;n<64 && !cpu.halted;n++){
        if(cpu.instrucoes_executadas==3 && cpu.interrupcoes_atendidas==0 && !barramento.irq)
            cpu_solicitar_interrupcao(&cpu);      /* pedido de interrupcao antes da 4a instrucao */
        if(!cpu_step(&cpu,true)) break;
    }
    cpu_mostrar_estado(&cpu);
    printf("MEM[0x400]=%u | contador da rotina de interrupcao MEM[0x2028]=%u\n",palavra(0x400),palavra(END_CONT_INT));
    printf("Resultado esperado: x1=10, x2=5, x3=15, MEM[0x400]=15, x4=15, x5=7, x6=10 (MAX) e 1 interrupcao.\n");
}

static void resultados_programa_teste(void){
    video_mostrar(cpu.instrucoes_executadas,false);   /* so reenvia se a tela mudou */
    printf("Parada: %s\n",cpu.motivo_parada);
    printf("MEM[0x2020] maior (MAX) = %d | MEM[0x2024] soma = %d | MEM[0x2028] interrupcoes = %u\n",
           (int32_t)palavra(END_RESULT_MAX),(int32_t)palavra(END_RESULT_SOMA),palavra(END_CONT_INT));
    printf("Esperado: maior = 42 e soma = 87 para o vetor {7, -3, 42, 15, -8, 23, 0, 11}.\n");
    computador_estatisticas(&cpu);
}

/* 2 - programa de teste completo com teclas simuladas (sempre termina sozinho) */
static void programa_teste_automatico(void){
    computador_reset(&cpu); programa_carregar_teste();
    printf("\n=== PROGRAMA DE TESTE: vetor na RAM + MAX + VRAM + teclado/interrupcao ===\n");
    printf("A VRAM e enviada ao terminal a cada %u instrucoes (quando muda).\n",config_es.intervalo_vram);
    printf("O simulador envia a tecla 'i' apos 1500 instrucoes (interrupcao) e 'q' apos 2500 (fim).\n");
    cpu_executar(&cpu,1500,false);
    if(!cpu.halted){ printf("\n[TECLADO] tecla 'i' pressionada (simulada)\n"); perifericos_tecla('i'); cpu_executar(&cpu,1000,false); }
    if(!cpu.halted){ printf("\n[TECLADO] tecla 'q' pressionada (simulada)\n"); perifericos_tecla('q'); cpu_executar(&cpu,LIMITE_EXECUCAO,false); }
    resultados_programa_teste();
}

/* 3 - programa de teste esperando o teclado real */
static void programa_teste_interativo(void){
    computador_reset(&cpu); programa_carregar_teste();
    printf("\n=== PROGRAMA DE TESTE INTERATIVO ===\nTecle 'i' para gerar interrupcao, 'q' para terminar o programa e ESC para pausar.\n");
    cpu_executar(&cpu,LIMITE_EXECUCAO,false);
    resultados_programa_teste();
}

/* 4 - entrada manual (mantida do projeto original) */
static void entrada_manual(void){
    uint32_t programa[128], valor; unsigned qtd=0;
    computador_reset(&cpu);
    cpu_escrever_reg(&cpu,1,10); cpu_escrever_reg(&cpu,2,5);
    printf("\nDigite instrucoes hexadecimais de 32 bits (0 encerra; maximo 127).\n");
    printf("O programa e gravado na RAM a partir de 0x00000. Os registradores comecam com x1=10 e x2=5.\n");
    while(qtd<127){ printf("Instrucao %u: 0x",qtd); if(scanf("%x",&valor)!=1) return; if(valor==0) break; programa[qtd++]=valor; }
    programa[qtd++]=0x00100073u;                    /* EBREAK automatico no final */
    programa_carregar_palavras(programa,qtd,ENDERECO_RESET);
    programa_garantir_isr();
    printf("\n=== EXECUCAO MANUAL ===\n");
    cpu_executar(&cpu,500,true);                    /* mostra ate 500 instrucoes */
    if(!cpu.halted){ printf("... continuando sem mostrar cada instrucao ...\n"); cpu_executar(&cpu,1000000u,false); }
    cpu_mostrar_estado(&cpu);
}

static void executar_arquivo(const char *arquivo,bool depurar){
    computador_reset(&cpu);
    if(!programa_carregar_hex(arquivo)) return;
    programa_garantir_isr();
    if(depurar){ depurador_executar(&cpu); return; }
    printf("Executando '%s' (ESC pausa, 'i' gera interrupcao)...\n",arquivo);
    cpu_executar(&cpu,LIMITE_EXECUCAO,false);
    video_mostrar(cpu.instrucoes_executadas,true);
    cpu_mostrar_estado(&cpu);
    computador_estatisticas(&cpu);
}

/* Benchmark: roda o mesmo programa com e sem cache, sem trace, medindo o tempo real */
static void benchmark(const char *arquivo){
    ConfigES salvo=config_es; bool cache_salva=computador_usar_cache;
    config_es.intervalo_vram=0; config_es.teclado_ativo=false; config_es.mostrar_eventos=false;
    for(int rodada=0;rodada<2;rodada++){
        computador_usar_cache=(rodada==0);
        computador_reset(&cpu);
        if(arquivo){ if(!programa_carregar_hex(arquivo)) break; programa_garantir_isr(); }
        else programa_carregar_benchmark(TAMANHO_BENCH);
        clock_t t0=clock();
        uint64_t n=cpu_executar(&cpu,LIMITE_EXECUCAO*4u,false);
        double s=(double)(clock()-t0)/CLOCKS_PER_SEC;
        printf("\n=== BENCHMARK: %s | cache %s ===\n",arquivo?arquivo:"bubble sort de 400 inteiros",computador_usar_cache?"LIGADA":"DESLIGADA");
        printf("instrucoes=%" PRIu64 " | tempo=%.3f s | desempenho=%.2f MIPS | parada: %s\n",n,s,s>0.0?(double)n/s/1e6:0.0,cpu.motivo_parada);
        printf("acessos ao barramento: %" PRIu64 " leituras e %" PRIu64 " escritas\n",barramento.leituras,barramento.escritas);
        cache_mostrar_estatisticas();
        if(rodada==0) pipeline_relatorio();
        if(!arquivo) printf("vetor ordenado: %s | maior valor (MAX) = %u\n",palavra(END_DADOS)?"sim":"NAO",palavra(END_DADOS+4u));
    }
    config_es=salvo; computador_usar_cache=cache_salva;
}

static void configuracoes(void){
    unsigned v;
    printf("\nN da E/S programada (VRAM a cada N instrucoes, 0 = desligado) [%u]: ",config_es.intervalo_vram);
    if(scanf("%u",&v)==1) config_es.intervalo_vram=v;
    printf("Cache (1 = ligada, 0 = desligada) [%d]: ",(int)computador_usar_cache);
    if(scanf("%u",&v)==1) computador_usar_cache=(v!=0);
    printf("Teclado real durante a execucao (1/0) [%d]: ",(int)config_es.teclado_ativo);
    if(scanf("%u",&v)==1) config_es.teclado_ativo=(v!=0);
}

static void uso(void){
    printf("Uso: main [opcoes] [arquivo.hex]\n"
           "  (sem argumentos)       menu interativo\n"
           "  --testes               executa os testes automaticos (codigo de saida 0 = todos passaram)\n"
           "  --basica               demonstracao basica passo a passo\n"
           "  --demo                 programa de teste completo com teclas simuladas\n"
           "  --executar <arq.hex>   carrega e executa um programa\n"
           "  --depurar <arq.hex>    carrega o programa no modo interativo\n"
           "  --bench [arq.hex]      benchmark com e sem cache (padrao: bubble sort)\n"
           "  --exportar <arq.hex>   grava o programa de teste em formato .hex\n"
           "  --exportar-bench <arq> grava o benchmark em formato .hex\n"
           "  -n <N>                 E/S programada: VRAM a cada N instrucoes\n"
           "  --sem-cache            desliga a cache\n");
}

int main(int argc,char **argv){
    int op;
    for(int k=1;k<argc;k++){
        const char *a=argv[k];
        if(!strcmp(a,"-n") && k+1<argc){ config_es.intervalo_vram=(uint32_t)strtoul(argv[++k],NULL,10); continue; }
        if(!strcmp(a,"--sem-cache")){ computador_usar_cache=false; continue; }
        if(!strcmp(a,"--testes")) return executar_testes()==0?0:1;
        if(!strcmp(a,"--basica")){ demonstracao_basica(); return 0; }
        if(!strcmp(a,"--demo")){ programa_teste_automatico(); return 0; }
        if(!strcmp(a,"--bench")){ benchmark(k+1<argc?argv[k+1]:NULL); return 0; }
        if(!strcmp(a,"--exportar") && k+1<argc){ computador_reset(&cpu); programa_carregar_teste(); return programa_exportar_hex(argv[k+1],"Programa de teste: vetor + MAX + VRAM + teclado/interrupcao")?0:1; }
        if(!strcmp(a,"--exportar-bench") && k+1<argc){ computador_reset(&cpu); programa_carregar_benchmark(TAMANHO_BENCH); return programa_exportar_hex(argv[k+1],"Benchmark: bubble sort de 400 inteiros")?0:1; }
        if(!strcmp(a,"--executar") && k+1<argc){ executar_arquivo(argv[k+1],false); return 0; }
        if(!strcmp(a,"--depurar") && k+1<argc){ executar_arquivo(argv[k+1],true); return 0; }
        if(!strcmp(a,"-h") || !strcmp(a,"--ajuda")){ uso(); return 0; }
        if(a[0]!='-'){ executar_arquivo(a,false); return 0; }
        printf("Opcao desconhecida: %s\n",a); uso(); return 1;
    }

    do {printf("\n===== SIMULADOR DE COMPUTADOR RISC-V RV32I - GRUPO 7 (MAX) =====\n"
               "1 - Demonstracao basica (passo a passo, com interrupcao)\n"
               "2 - Programa de teste completo (teclas simuladas)\n"
               "3 - Programa de teste interativo (tecle i / q)\n"
               "4 - Entrada manual de instrucoes (hexadecimal)\n"
               "5 - Executar testes automaticos\n"
               "6 - Carregar e executar arquivo .hex\n"
               "7 - Modo interativo (depurador) com o programa de teste\n"
               "8 - Benchmark (desempenho, cache e pipeline)\n"
               "9 - Configuracoes (N da VRAM, cache, teclado)\n"
               "0 - Sair\nOpcao: ");
        if(scanf("%d",&op)!=1) return 0;

        switch(op){
        case 1: demonstracao_basica(); break;
        case 2: programa_teste_automatico(); break;
        case 3: programa_teste_interativo(); break;
        case 4: entrada_manual(); break;
        case 5: executar_testes(); break;
        case 6: { char arq[260]; printf("Arquivo .hex: "); if(scanf("%259s",arq)==1) executar_arquivo(arq,false); break; }
        case 7: computador_reset(&cpu); programa_carregar_teste(); depurador_executar(&cpu); break;
        case 8: benchmark(NULL); break;
        case 9: configuracoes(); break;
        case 0: break;
        default: printf("Opcao invalida.\n");
        }
    }while(op!=0); return 0;
}
