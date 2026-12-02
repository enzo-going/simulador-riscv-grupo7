#include <stdio.h>
#include <stdint.h>
#include "cpu.h"
#include "testes/testes.h"

/* Codigos de maquina usados na demonstracao, todos codificados em 32 bits. */
static const uint32_t programa_demo[]={
    0x00A00093, /* ADDI x1,x0,10 */
    0x00500113, /* ADDI x2,x0,5 */
    0x002081B3, /* ADD x3,x1,x2 */
    0x00302023, /* SW x3,0(x0) */
    0x00002203, /* LW x4,0(x0) */
    0x00418463, /* BEQ x3,x4,+8 */
    0x06300293, /* ADDI x5,x0,99 (sera pulada) */
    0x00700293  /* ADDI x5,x0,7 */
};

static void demonstracao(void){
    CPU cpu; cpu_inicializar(&cpu); printf("\n=== DEMONSTRACAO AUTOMATICA ===\n");
    
    
    for(uint32_t n=0;n<8;n++){
        if(n==3) cpu_solicitar_interrupcao(&cpu); /* interrupcao apos a quarta instrucao */
        if(!cpu_step(&cpu,programa_demo,8,true)) break;
    }


    cpu_mostrar_estado(&cpu);
    printf("Resultado esperado: x1=10, x2=5, x3=15, MEM[0]=15, x4=15, x5=7.\n");
}

static void entrada_manual(void){

    CPU cpu; uint32_t programa[128], valor; unsigned qtd=0; cpu_inicializar(&cpu);

    cpu_escrever_reg(&cpu,1,10); cpu_escrever_reg(&cpu,2,5);

    printf("\nDigite instrucoes hexadecimais de 32 bits (0 encerra; maximo 128).\n");
    
    while(qtd<128){printf("Instrucao %u: 0x",qtd); if(scanf("%x",&valor)!=1) return; if(valor==0)break; programa[qtd++]=valor;}

    printf("\n=== EXECUCAO MANUAL ===\n"); cpu_executar(&cpu,programa,qtd,qtd,true); cpu_mostrar_estado(&cpu);
}


int main(void){
    int op; 
    do {printf("\n===== SIMULADOR CPU DIDATICA RV32I =====\n1 - Demonstracao automatica\n2 - Entrada manual (hexadecimal)\n3 - Executar testes automaticos\n0 - Sair\nOpcao: "); if(scanf("%d",&op)!=1)return 0;

        
        switch(op){case 1:demonstracao();break;case 2:entrada_manual();break;case 3:executar_testes();break;case 0:break;default:printf("Opcao invalida.\n");}
    
    }while(op!=0); return 0;
}
