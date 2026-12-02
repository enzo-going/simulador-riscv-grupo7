#include <stdio.h>
#include <stdint.h>
#include "testes.h"
#include "../cpu.h"
#include "../decodificador.h"
#include "../ula.h"

static uint32_t enc_r(uint32_t op,uint32_t f3,uint32_t f7,uint32_t rd,uint32_t a,uint32_t b){return (f7<<25)|(b<<20)|(a<<15)|(f3<<12)|(rd<<7)|op;}

static uint32_t enc_i(uint32_t imm,uint32_t a,uint32_t f3,uint32_t rd,uint32_t op){return ((imm&0xFFFu)<<20)|(a<<15)|(f3<<12)|(rd<<7)|op;}

static uint32_t enc_b(int imm,uint32_t a,uint32_t b,uint32_t f3){uint32_t v=(uint32_t)imm&0x1FFFu;return (((v>>12)&1u)<<31)|(((v>>5)&0x3Fu)<<25)|(b<<20)|(a<<15)|(f3<<12)|(((v>>1)&0xFu)<<8)|(((v>>11)&1u)<<7)|0x63u;}

static int verificar(const char *nome,uint32_t codigo,Operacao esperada){Instrucao i;int ok=decodificar(codigo,&i)&&i.operacao==esperada;printf("%-8s %s\n",nome,ok?"OK":"FALHOU");return ok;}

static int testar_execucao(const char *nome,uint32_t codigo,uint8_t rd,uint32_t esperado){
    CPU c; cpu_inicializar(&c); cpu_escrever_reg(&c,2,12); cpu_escrever_reg(&c,3,3);
    uint32_t programa[1]={codigo}; int executou=cpu_step(&c,programa,1,false);
    int ok=executou && cpu_ler_reg(&c,rd)==esperado;
    printf("EXEC %-5s %s (obtido=%u, esperado=%u)\n",nome,ok?"OK":"FALHOU",cpu_ler_reg(&c,rd),esperado); return ok;
}

void executar_testes(void){
    int ok=0,total=0; printf("\n=== TESTES DE DECODIFICACAO E ULA ===\n");

 #define T(n,c,o) do{total++;ok+=verificar(n,c,o);}while(0)
    T("ADD",enc_r(0x33,0,0,1,2,3),OP_ADD); T("SUB",enc_r(0x33,0,0x20,1,2,3),OP_SUB);
    T("SLL",enc_r(0x33,1,0,1,2,3),OP_SLL); T("SLT",enc_r(0x33,2,0,1,2,3),OP_SLT); T("SLTU",enc_r(0x33,3,0,1,2,3),OP_SLTU);

    T("XOR",enc_r(0x33,4,0,1,2,3),OP_XOR); T("SRL",enc_r(0x33,5,0,1,2,3),OP_SRL); T("SRA",enc_r(0x33,5,0x20,1,2,3),OP_SRA); T("OR",enc_r(0x33,6,0,1,2,3),OP_OR); T("AND",enc_r(0x33,7,0,1,2,3),OP_AND);
    T("ADDI",enc_i(1,2,0,1,0x13),OP_ADDI); T("SLTI",enc_i(1,2,2,1,0x13),OP_SLTI); T("SLTIU",enc_i(1,2,3,1,0x13),OP_SLTIU); T("XORI",enc_i(1,2,4,1,0x13),OP_XORI); T("ORI",enc_i(1,2,6,1,0x13),OP_ORI); 

    T("ANDI",enc_i(1,2,7,1,0x13),OP_ANDI); T("SLLI",enc_i(1,2,1,1,0x13),OP_SLLI); T("SRLI",enc_i(1,2,5,1,0x13),OP_SRLI); T("SRAI",enc_i((0x20u<<5)|1u,2,5,1,0x13),OP_SRAI);
    T("LW",enc_i(0,2,2,1,0x03),OP_LW); T("SW",((0u>>5)<<25)|(3u<<20)|(2u<<15)|(2u<<12)|((0u&31u)<<7)|0x23u,OP_SW);

    T("BEQ",enc_b(8,1,2,0),OP_BEQ); T("BNE",enc_b(8,1,2,1),OP_BNE); T("BLT",enc_b(8,1,2,4),OP_BLT); T("BGE",enc_b(8,1,2,5),OP_BGE); T("BLTU",enc_b(8,1,2,6),OP_BLTU); T("BGEU",enc_b(8,1,2,7),OP_BGEU);
    T("MAX",enc_r(0x0B,0,0,1,2,3),OP_MAX);

 #undef T
    total++; {int r=ula_executar(OP_MAX,9,4)==9;ok+=r;printf("MAX ULA  %s\n",r?"OK":"FALHOU");}
    total++; {int r=ula_executar(OP_SRA,0x80000000u,1)==0xC0000000u;ok+=r;printf("SRA      %s\n",r?"OK":"FALHOU");}
    printf("\n=== TESTES DE EXECUCAO ===\n");

 #define E(n,c,d,v) do{total++;ok+=testar_execucao(n,c,d,v);}while(0)
    E("ADD",enc_r(0x33,0,0,1,2,3),1,15); E("SUB",enc_r(0x33,0,0x20,1,2,3),1,9);
    E("SLL",enc_r(0x33,1,0,1,2,3),1,96); E("SLT",enc_r(0x33,2,0,1,3,2),1,1); E("SLTU",enc_r(0x33,3,0,1,3,2),1,1);

    E("XOR",enc_r(0x33,4,0,1,2,3),1,15); E("SRL",enc_r(0x33,5,0,1,2,3),1,1); E("SRA",enc_r(0x33,5,0x20,1,2,3),1,1); E("OR",enc_r(0x33,6,0,1,2,3),1,15); E("AND",enc_r(0x33,7,0,1,2,3),1,0);
    E("ADDI",enc_i(4,2,0,1,0x13),1,16); E("SLTI",enc_i(15,2,2,1,0x13),1,1); E("SLTIU",enc_i(15,2,3,1,0x13),1,1); E("XORI",enc_i(3,2,4,1,0x13),1,15); E("ORI",enc_i(3,2,6,1,0x13),1,15); E("ANDI",enc_i(3,2,7,1,0x13),1,0);

    E("SLLI",enc_i(2,2,1,1,0x13),1,48); E("SRLI",enc_i(2,2,5,1,0x13),1,3); E("SRAI",enc_i((0x20u<<5)|2u,2,5,1,0x13),1,3);
    E("MAX",enc_r(0x0B,0,0,1,2,3),1,12);

 #undef E
    total++; {CPU c;cpu_inicializar(&c);c.memoria[0]=77;uint32_t p[1]={enc_i(0,0,2,1,0x03)};int r=cpu_step(&c,p,1,false)&&cpu_ler_reg(&c,1)==77;ok+=r;printf("EXEC LW    %s\n",r?"OK":"FALHOU");}
    total++; {CPU c;cpu_inicializar(&c);cpu_escrever_reg(&c,2,55);uint32_t p[1]={((2u)<<20)|(0u<<15)|(2u<<12)|(0u<<7)|0x23u};int r=cpu_step(&c,p,1,false)&&c.memoria[0]==55;ok+=r;printf("EXEC SW    %s\n",r?"OK":"FALHOU");}

    total++; {CPU c;cpu_inicializar(&c);cpu_escrever_reg(&c,2,5);cpu_escrever_reg(&c,3,5);uint32_t p[1]={enc_b(8,2,3,0)};int r=cpu_step(&c,p,1,false)&&c.pc==8;ok+=r;printf("EXEC BEQ   %s\n",r?"OK":"FALHOU");}
    total++; {CPU c;cpu_inicializar(&c);cpu_escrever_reg(&c,2,5);cpu_escrever_reg(&c,3,5);uint32_t p[1]={enc_b(8,2,3,1)};int r=cpu_step(&c,p,1,false)&&c.pc==4;ok+=r;printf("EXEC BNE   %s\n",r?"OK":"FALHOU");}

    total++; {CPU c;cpu_inicializar(&c);cpu_escrever_reg(&c,2,3);cpu_escrever_reg(&c,3,5);uint32_t p[1]={enc_b(8,2,3,4)};int r=cpu_step(&c,p,1,false)&&c.pc==8;ok+=r;printf("EXEC BLT   %s\n",r?"OK":"FALHOU");}
    total++; {CPU c;cpu_inicializar(&c);cpu_escrever_reg(&c,2,5);cpu_escrever_reg(&c,3,3);uint32_t p[1]={enc_b(8,2,3,5)};int r=cpu_step(&c,p,1,false)&&c.pc==8;ok+=r;printf("EXEC BGE   %s\n",r?"OK":"FALHOU");}
    
    total++; {CPU c;cpu_inicializar(&c);cpu_escrever_reg(&c,2,3);cpu_escrever_reg(&c,3,5);uint32_t p[1]={enc_b(8,2,3,6)};int r=cpu_step(&c,p,1,false)&&c.pc==8;ok+=r;printf("EXEC BLTU  %s\n",r?"OK":"FALHOU");}
    total++; {CPU c;cpu_inicializar(&c);cpu_escrever_reg(&c,2,5);cpu_escrever_reg(&c,3,3);uint32_t p[1]={enc_b(8,2,3,7)};int r=cpu_step(&c,p,1,false)&&c.pc==8;ok+=r;printf("EXEC BGEU  %s\n",r?"OK":"FALHOU");}
    printf("\nResultado: %d/%d verificacoes passaram.\n",ok,total);
}
