#include <stdio.h>
#include "cpu.h"
#include "registradores.h"
#include "decodificador.h"
#include "ula.h"
#include "instrucoes/aritmeticas.h"
#include "instrucoes/logicas.h"
#include "instrucoes/memoria.h"
#include "instrucoes/desvios.h"

void cpu_inicializar(CPU *c){ *c=(CPU){0}; }
void cpu_reset(CPU *c){ cpu_inicializar(c); }

uint32_t cpu_ler_reg(const CPU *c,uint8_t n){return registrador_ler(c,n);}

void cpu_escrever_reg(CPU *c,uint8_t n,uint32_t v){registrador_escrever(c,n,v);}
void cpu_solicitar_interrupcao(CPU *c){c->interrupcao_pendente=true;}

bool cpu_buscar_instrucao(CPU *c,const uint32_t *prog,uint32_t qtd,uint32_t *out){

    if((c->pc&3u)!=0 || c->pc/4u>=qtd) return false;
    *out=prog[c->pc/4u];
    return true;
}

/* Interrupcao didatica: salva o PC, executa uma rotina simulada e retorna ao ponto salvo.
   Nao representa ainda os registradores CSR/mtvec/mepc completos da especificacao. */

static void cpu_atender_interrupcao(CPU *c){

    c->pc_salvo_interrupcao=c->pc; c->em_interrupcao=true; c->pc=ENDERECO_INTERRUPCAO;

    printf("\n[INTERRUPCAO] Vetor 0x%08X | PC salvo=0x%08X\n",ENDERECO_INTERRUPCAO,c->pc_salvo_interrupcao);

    c->registradores[31]++; /* rotina de servico demonstrativa: incrementa x31 */
    c->interrupcoes_atendidas++; c->pc=c->pc_salvo_interrupcao; c->em_interrupcao=false; c->interrupcao_pendente=false;
    printf("[INTERRUPCAO] Tratamento concluido; retorno ao PC=0x%08X\n\n",c->pc);
}


bool cpu_step(CPU *c,const uint32_t *prog,uint32_t qtd,bool mostrar){

    uint32_t bruto; Instrucao i; uint32_t pc_atual=c->pc; bool branch=false; uint32_t proximo_pc;

    /* FETCH */
    if(!cpu_buscar_instrucao(c,prog,qtd,&bruto)) return false;

    /* DECODE */
    if(!decodificar(bruto,&i)){printf("Instrucao invalida em PC=0x%08X: 0x%08X\n",pc_atual,bruto);c->halted=true;return false;}

    proximo_pc=pc_atual+4u; c->pc=proximo_pc;

    if(mostrar) printf("PC=0x%08X | 0x%08X | %-5s | %s\n",pc_atual,bruto,i.nome,i.categoria);

    /* EXECUTE / MEMORY / WRITE BACK */
    bool ok=true;

    switch(i.operacao){

        case OP_ADD:case OP_SUB:case OP_ADDI:case OP_SLT:case OP_SLTU:case OP_SLTI:case OP_SLTIU:case OP_MAX:
        ok=executar_aritmetica(c,&i);break;

        case OP_SLL:case OP_SRL:case OP_SRA:case OP_XOR:case OP_OR:case OP_AND:case OP_XORI:case OP_ORI:case OP_ANDI:case OP_SLLI:case OP_SRLI:case OP_SRAI:
        ok=executar_logica(c,&i);break;

        case OP_LW:case OP_SW: ok=executar_memoria(c,&i);break;

        case OP_BEQ:case OP_BNE:case OP_BLT:case OP_BGE:case OP_BLTU:case OP_BGEU:
        c->pc=pc_atual; /* branch usa o endereco da propria instrucao */

        ok=executar_desvio(c,&i,&branch);
        if(!branch) c->pc=proximo_pc;
        break;
        default:ok=false;break;
    }

    if(!ok){printf("Falha ao executar %s (endereco de memoria invalido ou operacao nao suportada).\n",i.nome);c->halted=true;return false;}

    if(branch && mostrar) printf("  Desvio realizado; novo PC=0x%08X\n",c->pc);
    c->instrucoes_executadas++;

    if(c->interrupcao_pendente && !c->em_interrupcao) cpu_atender_interrupcao(c);
    return true;
}

void cpu_executar(CPU *c,const uint32_t *p,uint32_t qtd,uint32_t limite,bool mostrar){
    uint32_t n=0; while(n<limite && !c->halted && cpu_step(c,p,qtd,mostrar)) n++;
}

void cpu_mostrar_estado(const CPU *c){

    printf("\n--- REGISTRADORES ---\n"); for(int i=0;i<NUM_REGISTRADORES;i++) printf("x%-2d = 0x%08X (%u)%s",i,c->registradores[i],c->registradores[i],(i%2)?"\n":"    ");

    printf("\nPC=0x%08X | instrucoes=%u | interrupcoes=%u\n",c->pc,c->instrucoes_executadas,c->interrupcoes_atendidas);
    
    printf("--- MEMORIA (primeiras 8 palavras) ---\n"); for(int i=0;i<8;i++) printf("MEM[%02d] = 0x%08X (%u)\n",i*4,c->memoria[i],c->memoria[i]);
}
