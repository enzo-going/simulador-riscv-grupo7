#include <stdio.h>
#include <string.h>
#include <inttypes.h>
#include "cpu.h"
#include "registradores.h"
#include "decodificador.h"
#include "barramento.h"
#include "mmu.h"
#include "perifericos.h"
#include "pipeline.h"
#include "instrucoes/aritmeticas.h"
#include "instrucoes/logicas.h"
#include "instrucoes/memoria.h"
#include "instrucoes/desvios.h"

static const char *NOMES_ABI[NUM_REGISTRADORES]={
    "zero","ra","sp","gp","tp","t0","t1","t2","s0","s1","a0","a1","a2","a3","a4","a5",
    "a6","a7","s2","s3","s4","s5","s6","s7","s8","s9","s10","s11","t3","t4","t5","t6"};

const char *cpu_nome_reg(uint8_t n){ return n<NUM_REGISTRADORES?NOMES_ABI[n]:"?"; }

void cpu_inicializar(CPU *c){
    memset(c,0,sizeof *c);
    c->pc=ENDERECO_RESET;
    c->mtvec=ENDERECO_INTERRUPCAO;
    c->mie=true;                       /* interrupcoes habilitadas apos o reset */
    c->registradores[2]=TOPO_PILHA;    /* sp aponta para o topo da RAM principal */
    c->motivo_parada="";
}
void cpu_reset(CPU *c){ cpu_inicializar(c); }

uint32_t cpu_ler_reg(const CPU *c,uint8_t n){return registrador_ler(c,n);}
void cpu_escrever_reg(CPU *c,uint8_t n,uint32_t v){registrador_escrever(c,n,v);}

/* Interrupcao de software: o pedido e colocado na linha de interrupcao do barramento de controle */
void cpu_solicitar_interrupcao(CPU *c){ (void)c; barramento_pedir_interrupcao(IRQ_SOFTWARE); }

static void parar(CPU *c,const char *motivo){ c->halted=true; c->motivo_parada=motivo; }

/* FETCH: o PC aponta para a memoria principal; a palavra chega pelo barramento (via MMU/cache) */
bool cpu_buscar_instrucao(CPU *c,uint32_t *out){
    if((c->pc&3u)!=0 || c->pc>RAM_FIM) return false;
    return mmu_ler(c->pc,out);
}

/* Ciclo de interrupcao (figura 7): verificado ao final de cada instrucao */
static void cpu_verificar_interrupcao(CPU *c,bool mostrar){
    if(!barramento.irq || !c->mie || c->halted) return;
    c->mepc=c->pc;                 /* salva o endereco de retorno */
    c->mcause=barramento.irq_origem;
    c->mie=false;                  /* sem novas interrupcoes durante o tratamento */
    c->em_interrupcao=true;
    c->pc=c->mtvec;                /* desvia para a rotina que esta na RAM */
    c->interrupcoes_atendidas++;
    barramento_limpar_interrupcao();
    if(mostrar || config_es.mostrar_eventos)
        printf("[INTERRUPCAO] origem=%s | PC salvo (mepc)=0x%08X | rotina em 0x%08X\n",
               c->mcause==IRQ_TECLADO?"teclado":"software",c->mepc,c->pc);
}

bool cpu_step(CPU *c,bool mostrar){
    uint32_t bruto; Instrucao i; uint32_t pc_atual=c->pc; bool tomado=false; bool ok=true;
    if(c->halted) return false;

    /* FETCH */
    if(!cpu_buscar_instrucao(c,&bruto)){
        printf("Erro de busca: PC=0x%08X desalinhado ou fora da RAM principal.\n",pc_atual);
        parar(c,"erro de busca"); return false;
    }

    /* DECODE: decodificador + gerador de imediatos + unidade de controle */
    if(!decodificar(bruto,&i)){
        printf("Instrucao invalida em PC=0x%08X: 0x%08X\n",pc_atual,bruto);
        parar(c,"instrucao invalida"); return false;
    }
    i.pc=pc_atual;
    c->pc=pc_atual+4u;             /* somador PC + 4 */

    if(mostrar){ char txt[64]; desmontar(&i,txt,sizeof txt); printf("PC=0x%08X | 0x%08X | %-26s | %s\n",pc_atual,bruto,txt,i.categoria); }

    /* EXECUTE / MEMORY / WRITE BACK */
    switch(i.operacao){
    case OP_ADD: case OP_SUB: case OP_ADDI: case OP_SLT: case OP_SLTU: case OP_SLTI: case OP_SLTIU:
    case OP_MAX: case OP_LUI: case OP_AUIPC:
        ok=executar_aritmetica(c,&i); break;
    case OP_SLL: case OP_SRL: case OP_SRA: case OP_XOR: case OP_OR: case OP_AND:
    case OP_XORI: case OP_ORI: case OP_ANDI: case OP_SLLI: case OP_SRLI: case OP_SRAI:
        ok=executar_logica(c,&i); break;
    case OP_LW: case OP_SW:
        ok=executar_memoria(c,&i); break;
    case OP_BEQ: case OP_BNE: case OP_BLT: case OP_BGE: case OP_BLTU: case OP_BGEU: case OP_JAL: case OP_JALR:
        ok=executar_desvio(c,&i,&tomado); break;
    case OP_FENCE: break;                                  /* sem efeito: execucao sequencial */
    case OP_ECALL: parar(c,"ECALL (fim do programa)"); break;
    case OP_EBREAK: parar(c,"EBREAK (fim do programa)"); break;
    case OP_MRET:                                          /* retorno da rotina de interrupcao */
        c->pc=c->mepc; c->mie=true; c->em_interrupcao=false;
        if(mostrar || config_es.mostrar_eventos) printf("[INTERRUPCAO] MRET: retorno ao programa em PC=0x%08X\n",c->pc);
        break;
    default: ok=false; break;
    }

    if(!ok){
        printf("Falha ao executar %s em PC=0x%08X (endereco invalido no barramento).\n",i.nome,pc_atual);
        parar(c,"erro de execucao"); return false;
    }
    if(tomado && mostrar) printf("  Desvio realizado; novo PC=0x%08X\n",c->pc);
    c->instrucoes_executadas++;
    pipeline_registrar(&i,tomado);
    perifericos_apos_instrucao(c->instrucoes_executadas);
    cpu_verificar_interrupcao(c,mostrar);
    return true;
}

uint64_t cpu_executar(CPU *c,uint64_t limite,bool mostrar){
    uint64_t n=0;
    while(n<limite && !c->halted){
        if(!cpu_step(c,mostrar)) break;
        n++;
        if(perifericos_pausa_solicitada()){ printf("Execucao pausada (ESC).\n"); break; }
    }
    return n;
}

void cpu_mostrar_estado(const CPU *c){
    printf("\n--- REGISTRADORES ---\n");
    for(int i=0;i<NUM_REGISTRADORES;i++){
        char nome[16]; snprintf(nome,sizeof nome,"x%d/%s",i,NOMES_ABI[i]);
        printf("%-8s= 0x%08X (%11d)%s",nome,c->registradores[i],(int32_t)c->registradores[i],(i%2)?"\n":"   ");
    }
    printf("PC=0x%08X | instrucoes=%" PRIu64 " | interrupcoes=%u | MIE=%d | mepc=0x%08X%s%s\n",
           c->pc,c->instrucoes_executadas,c->interrupcoes_atendidas,(int)c->mie,c->mepc,
           c->halted?" | parada: ":"",c->halted?c->motivo_parada:"");
}
