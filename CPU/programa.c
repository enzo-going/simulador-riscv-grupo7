#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <errno.h>
#include <inttypes.h>
#include "barramento.h"
#include "programa.h"
#include "montador.h"
#include "ram.h"
#include "cpu.h"
#include "decodificador.h"
#include "perifericos.h"

/* ---------------- mini montador com rotulos (resolve desvios para frente) ---------------- */
#define MAX_ROTULOS     32
#define MAX_PENDENCIAS  64
#define MAX_REGIOES     8
#define LINHA(n)        ((n)*VIDEO_COLUNAS*4)          /* deslocamento de uma linha da tela na VRAM */

typedef struct { uint32_t endereco; int rotulo; char tipo; } Pendencia;
typedef struct { uint32_t inicio, fim; bool codigo; const char *nome; } Regiao;

static uint32_t pc_m, rotulos[MAX_ROTULOS];
static Pendencia pendencias[MAX_PENDENCIAS];
static int n_pendencias;
static Regiao regioes[MAX_REGIOES];
static int n_regioes;

static void montagem_inicio(void){ n_pendencias=0; n_regioes=0; memset(rotulos,0,sizeof rotulos); }
static void regiao(uint32_t inicio,uint32_t fim,bool codigo,const char *nome){
    if(n_regioes<MAX_REGIOES){ regioes[n_regioes].inicio=inicio; regioes[n_regioes].fim=fim; regioes[n_regioes].codigo=codigo; regioes[n_regioes].nome=nome; n_regioes++; }
}
static void emite(uint32_t w){ ram_escrever(pc_m,w); pc_m+=4u; }
static void rotulo(int r){ rotulos[r]=pc_m; }
static void pendente(uint32_t modelo,int r,char tipo){
    if(n_pendencias<MAX_PENDENCIAS){ pendencias[n_pendencias].endereco=pc_m; pendencias[n_pendencias].rotulo=r; pendencias[n_pendencias].tipo=tipo; n_pendencias++; }
    emite(modelo);
}
#define desvio(modelo,r) pendente(modelo,r,'B')
#define salto(modelo,r)  pendente(modelo,r,'J')

static void resolver(void){
    for(int k=0;k<n_pendencias;k++){
        Pendencia *p=&pendencias[k]; uint32_t w=0;
        int32_t off=(int32_t)(rotulos[p->rotulo]-p->endereco);
        ram_ler(p->endereco,&w);
        if(p->tipo=='B') w=(w&0x01FFF07Fu)|(enc_b(off,0,0,0)&0xFE000F80u);
        else             w=(w&0x00000FFFu)|(enc_j(off,0)&0xFFFFF000u);
        ram_escrever(p->endereco,w);
    }
    n_pendencias=0;
}

static uint32_t escreve_texto(uint32_t e,const char *s){
    for(;*s;s++,e+=4u) ram_escrever(e,(uint32_t)(unsigned char)*s);
    ram_escrever(e,0u);
    return e+4u;
}

bool programa_carregar_palavras(const uint32_t *p,uint32_t n,uint32_t e){
    for(uint32_t k=0;k<n;k++) if(!ram_escrever(e+4u*k,p[k])) return false;
    return true;
}

/* ---------------- rotina de interrupcao padrao (trecho fixo da RAM em 0x1000) ----------------
   Salva o contexto numa area fixa (0x7F0), sem depender de sp: funciona mesmo se o programa
   usar x2 como registrador comum (como a demonstracao basica e a entrada manual). */
static void instalar_isr_padrao(void){
    pc_m=ENDERECO_INTERRUPCAO;
    emite(SW(T0,(int32_t)END_SALVA_ISR,ZERO));              /* salva o contexto */
    emite(SW(T1,(int32_t)END_SALVA_ISR+4,ZERO));
    emite(LUI(T0,0xA0)); emite(ADDI(T0,T0,-1024));          /* t0 = 0x9FC00 (perifericos) */
    emite(LW(T1,4,T0));                                     /* le a tecla: limpa o status */
    emite(LUI(T0,0x2));                                     /* t0 = 0x2000 */
    emite(LW(T1,40,T0)); emite(ADDI(T1,T1,1)); emite(SW(T1,40,T0));   /* contador em 0x2028 */
    emite(LW(T1,(int32_t)END_SALVA_ISR+4,ZERO));            /* restaura o contexto */
    emite(LW(T0,(int32_t)END_SALVA_ISR,ZERO));
    emite(MRET());                                          /* volta ao programa principal */
    regiao(ENDERECO_INTERRUPCAO,pc_m,true,"rotina de interrupcao padrao");
}

void programa_garantir_isr(void){
    uint32_t w=0;
    ram_ler(ENDERECO_INTERRUPCAO,&w);
    if(w==0) instalar_isr_padrao();
}

/* ---------------- 1) demonstracao basica: o programa original do grupo, agora na RAM ---------------- */
void programa_carregar_demo_basica(void){
    montagem_inicio();
    pc_m=ENDERECO_RESET;
    emite(ADDI(1,0,10));       /* ADDI x1,x0,10 */
    emite(ADDI(2,0,5));        /* ADDI x2,x0,5 */
    emite(ADD(3,1,2));         /* ADD x3,x1,x2 */
    emite(SW(3,0x400,0));      /* SW x3,0x400(x0) */
    emite(LW(4,0x400,0));      /* LW x4,0x400(x0) */
    emite(BEQ(3,4,8));         /* BEQ x3,x4,+8 */
    emite(ADDI(5,0,99));       /* ADDI x5,x0,99 (sera pulada) */
    emite(ADDI(5,0,7));        /* ADDI x5,x0,7 */
    emite(MAX(6,1,2));         /* MAX x6,x1,x2 (Grupo 7) */
    emite(EBREAK());
    regiao(ENDERECO_RESET,pc_m,true,"demonstracao basica");
    instalar_isr_padrao();
}

/* ---------------- 2) programa de teste completo ----------------
   Usa: RAM (vetor e resultados), MAX (Grupo 7), LW/SW, desvios, JAL/JALR (sub-rotinas), LUI,
   VRAM (E/S programada), registrador de video, teclado mapeado e interrupcao externa. */
enum { L_ESCREVE_STR, L_FIM_STR, L_ESCREVE_NUM, L_DEZ_LACO, L_DEZ_FIM, L_LACO, L_ESPERA, L_FIM };

void programa_carregar_teste(void){
    static const int32_t vetor[8]={7,-3,42,15,-8,23,0,11};
    uint32_t t=END_TEXTOS, s_titulo, s_max, s_soma, s_int, s_ajuda;
    montagem_inicio();

    /* dados: textos (1 caractere ASCII por palavra, terminados em 0) */
    s_titulo=t; t=escreve_texto(t,"SIMULADOR RISC-V RV32I - GRUPO 7 (MAX)");
    s_max=t;    t=escreve_texto(t,"MAIOR VALOR (MAX) = ");
    s_soma=t;   t=escreve_texto(t,"SOMA DO VETOR     = ");
    s_int=t;    t=escreve_texto(t,"INTERRUPCOES (TECLA I): 0");
    s_ajuda=t;  t=escreve_texto(t,"TECLE I = INTERROMPER | Q = SAIR");

    pc_m=ENDERECO_RESET;
    emite(LUI(S0,0x80));                                   /* s0 = 0x80000: inicio da VRAM */
    emite(LUI(S1,0x2));                                    /* s1 = 0x2000: area de dados */
    /* textos fixos da tela */
    emite(LUI(A0,0x3)); emite(ADDI(A0,A0,(int32_t)(s_titulo-END_TEXTOS))); emite(ADDI(A1,S0,LINHA(0))); salto(JAL(RA,0),L_ESCREVE_STR);
    emite(LUI(A0,0x3)); emite(ADDI(A0,A0,(int32_t)(s_int-END_TEXTOS)));    emite(ADDI(A1,S0,LINHA(5))); salto(JAL(RA,0),L_ESCREVE_STR);
    emite(LUI(A0,0x3)); emite(ADDI(A0,A0,(int32_t)(s_ajuda-END_TEXTOS)));  emite(ADDI(A1,S0,LINHA(7))); salto(JAL(RA,0),L_ESCREVE_STR);
    /* vetor na RAM, gravado com SW */
    for(int k=0;k<8;k++){ emite(ADDI(T0,ZERO,vetor[k])); emite(SW(T0,4*k,S1)); }
    /* laco: maior valor com MAX e soma */
    emite(LW(S2,0,S1));                                    /* maior = v[0] */
    emite(ADDI(S3,ZERO,0));                                /* soma = 0 */
    emite(ADDI(T1,ZERO,0));                                /* deslocamento i*4 */
    emite(ADDI(T2,ZERO,32));                               /* fim = 8*4 */
    rotulo(L_LACO);
    emite(ADD(T3,S1,T1));
    emite(LW(T4,0,T3));                                    /* t4 = v[i] */
    emite(MAX(S2,S2,T4));                                  /* *** MAX (instrucao do Grupo 7) *** */
    emite(ADD(S3,S3,T4));                                  /* soma += v[i] */
    emite(ADDI(T1,T1,4));
    desvio(BLT(T1,T2,0),L_LACO);
    emite(SW(S2,32,S1));                                   /* 0x2020 = maior */
    emite(SW(S3,36,S1));                                   /* 0x2024 = soma */
    /* resultados na tela */
    emite(LUI(A0,0x3)); emite(ADDI(A0,A0,(int32_t)(s_max-END_TEXTOS)));  emite(ADDI(A1,S0,LINHA(2))); salto(JAL(RA,0),L_ESCREVE_STR);
    emite(ADDI(A0,S2,0)); salto(JAL(RA,0),L_ESCREVE_NUM);
    emite(LUI(A0,0x3)); emite(ADDI(A0,A0,(int32_t)(s_soma-END_TEXTOS))); emite(ADDI(A1,S0,LINHA(3))); salto(JAL(RA,0),L_ESCREVE_STR);
    emite(ADDI(A0,S3,0)); salto(JAL(RA,0),L_ESCREVE_NUM);
    /* pede ao controlador de video para mostrar a VRAM agora */
    emite(LUI(T0,0xA0)); emite(ADDI(T0,T0,-1024));         /* t0 = 0x9FC00 */
    emite(SW(ZERO,8,T0));                                  /* VIDEO_CONTROLE */
    /* espera a tecla 'q' consultando o teclado mapeado em memoria */
    rotulo(L_ESPERA);
    emite(LW(T1,0,T0));                                    /* TECLADO_STATUS */
    desvio(BEQ(T1,ZERO,0),L_ESPERA);
    emite(LW(T1,4,T0));                                    /* TECLADO_DADO */
    emite(ADDI(T2,ZERO,'q'));
    desvio(BEQ(T1,T2,0),L_FIM);
    emite(ADDI(T2,ZERO,'Q'));
    desvio(BNE(T1,T2,0),L_ESPERA);
    rotulo(L_FIM);
    emite(SW(ZERO,8,T0));                                  /* mostra a tela final */
    emite(EBREAK());
    /* sub-rotina: escreve texto (a0 = texto, a1 = posicao na VRAM) */
    rotulo(L_ESCREVE_STR);
    emite(LW(T5,0,A0));
    desvio(BEQ(T5,ZERO,0),L_FIM_STR);
    emite(SW(T5,0,A1));
    emite(ADDI(A0,A0,4));
    emite(ADDI(A1,A1,4));
    salto(JAL(ZERO,0),L_ESCREVE_STR);
    rotulo(L_FIM_STR);
    emite(JALR(ZERO,RA,0));                                /* ret */
    /* sub-rotina: escreve numero de 0 a 99 (a0 = valor, a1 = posicao) */
    rotulo(L_ESCREVE_NUM);
    emite(ADDI(T5,ZERO,0));                                /* dezenas = 0 */
    emite(ADDI(T6,ZERO,10));
    rotulo(L_DEZ_LACO);
    desvio(BLT(A0,T6,0),L_DEZ_FIM);
    emite(SUB(A0,A0,T6));
    emite(ADDI(T5,T5,1));
    salto(JAL(ZERO,0),L_DEZ_LACO);
    rotulo(L_DEZ_FIM);
    emite(ADDI(T5,T5,'0'));
    emite(SW(T5,0,A1));
    emite(ADDI(A0,A0,'0'));
    emite(SW(A0,4,A1));
    emite(ADDI(A1,A1,8));
    emite(JALR(ZERO,RA,0));
    regiao(ENDERECO_RESET,pc_m,true,"programa principal");
    resolver();

    /* rotina de interrupcao do teclado (trecho fixo da RAM em 0x1000) */
    pc_m=ENDERECO_INTERRUPCAO;
    emite(ADDI(SP,SP,-16));
    emite(SW(T0,0,SP)); emite(SW(T1,4,SP)); emite(SW(T2,8,SP));   /* salva o contexto */
    emite(LUI(T0,0xA0)); emite(ADDI(T0,T0,-1024));
    emite(LW(T1,4,T0));                                    /* le a tecla (limpa o status) */
    emite(LUI(T0,0x2));
    emite(LW(T2,40,T0)); emite(ADDI(T2,T2,1)); emite(SW(T2,40,T0));   /* conta em 0x2028 */
    emite(LUI(T0,0x80));
    emite(ADDI(T2,T2,'0'));
    emite(SW(T2,LINHA(5)+24*4,T0));                        /* atualiza o digito na tela */
    emite(LW(T2,8,SP)); emite(LW(T1,4,SP)); emite(LW(T0,0,SP));
    emite(ADDI(SP,SP,16));
    emite(MRET());
    regiao(ENDERECO_INTERRUPCAO,pc_m,true,"rotina de interrupcao (teclado)");
    regiao(END_TEXTOS,t,false,"textos (1 caractere ASCII por palavra)");
}

/* ---------------- 3) benchmark: gera vetor pseudoaleatorio, ordena (bubble sort) e confere ---------------- */
enum { B_GERA, B_EXTERNO, B_INTERNO, B_SEM_TROCA, B_FIM, B_VERIFICA, B_ERRO, B_OK };

void programa_carregar_benchmark(uint32_t n){
    if(n<2) n=2;
    if(n>2000) n=2000;
    montagem_inicio();
    pc_m=ENDERECO_RESET;
    emite(LUI(S1,END_BENCH>>12));                          /* s1 = vetor */
    emite(ADDI(S4,ZERO,(int32_t)n));                       /* s4 = n */
    emite(LUI(T0,0x12345)); emite(ADDI(T0,T0,0x678));      /* semente do xorshift32 */
    emite(ADDI(T1,ZERO,0));
    emite(ADDI(T4,S1,0));
    rotulo(B_GERA);                                        /* v[i] = xorshift32() & 1023 */
    emite(SLLI(T2,T0,13)); emite(XOR(T0,T0,T2));
    emite(SRLI(T2,T0,17)); emite(XOR(T0,T0,T2));
    emite(SLLI(T2,T0,5));  emite(XOR(T0,T0,T2));
    emite(ANDI(T3,T0,1023));
    emite(SW(T3,0,T4));
    emite(ADDI(T4,T4,4));
    emite(ADDI(T1,T1,1));
    desvio(BLT(T1,S4,0),B_GERA);
    emite(ADDI(S5,S4,-1));                                 /* limite = n-1 */
    rotulo(B_EXTERNO);
    desvio(BGE(ZERO,S5,0),B_FIM);                          /* enquanto limite > 0 */
    emite(ADDI(T1,ZERO,0));
    emite(ADDI(T5,S1,0));
    rotulo(B_INTERNO);
    emite(LW(T2,0,T5));
    emite(LW(T3,4,T5));
    desvio(BGE(T3,T2,0),B_SEM_TROCA);
    emite(SW(T3,0,T5));                                    /* troca v[j] e v[j+1] */
    emite(SW(T2,4,T5));
    rotulo(B_SEM_TROCA);
    emite(ADDI(T5,T5,4));
    emite(ADDI(T1,T1,1));
    desvio(BLT(T1,S5,0),B_INTERNO);
    emite(ADDI(S5,S5,-1));
    salto(JAL(ZERO,0),B_EXTERNO);
    rotulo(B_FIM);                                         /* confere a ordem e acha o maior com MAX */
    emite(ADDI(T1,ZERO,1)); emite(ADDI(T5,S1,0)); emite(LW(S2,0,S1)); emite(ADDI(A0,ZERO,1));
    rotulo(B_VERIFICA);
    desvio(BGE(T1,S4,0),B_OK);
    emite(LW(T2,0,T5)); emite(LW(T3,4,T5));
    emite(MAX(S2,S2,T3));
    desvio(BLT(T3,T2,0),B_ERRO);
    emite(ADDI(T5,T5,4)); emite(ADDI(T1,T1,1));
    salto(JAL(ZERO,0),B_VERIFICA);
    rotulo(B_ERRO);
    emite(ADDI(A0,ZERO,0));
    rotulo(B_OK);
    emite(LUI(T0,0x2)); emite(SW(A0,0,T0)); emite(SW(S2,4,T0));   /* 0x2000 = ordenado?, 0x2004 = maior */
    emite(EBREAK());
    regiao(ENDERECO_RESET,pc_m,true,"benchmark: bubble sort");
    resolver();
    instalar_isr_padrao();
}

/* ---------------- arquivos .hex: '@endereco' seguido de palavras de 32 bits; '#' ou ';' comenta ---------------- */
static bool ler_hex32(const char *texto,uint32_t *valor){
    if(!isxdigit((unsigned char)*texto)) return false;
    char *fim;
    errno=0;
    uintmax_t lido=strtoumax(texto,&fim,16);
    if(errno==ERANGE || *fim!='\0' || lido>UINT32_MAX) return false;
    *valor=(uint32_t)lido;
    return true;
}

bool programa_carregar_hex(const char *arquivo){
    FILE *f=fopen(arquivo,"rb");
    char linha[512]; uint32_t e=ENDERECO_RESET; unsigned n=0, nl=0;
    size_t tamanho=0, usados=0;
    const size_t max_bytes=16u*1024u*1024u;
    const uint32_t max_palavras=VRAM_FIM/4u+1u;
    if(!f){ printf("Nao foi possivel abrir '%s'.\n",arquivo); return false; }
    montagem_inicio();
    for(;;){
        int ch=fgetc(f);
        if(ch==EOF && ferror(f)){
            printf("Erro de leitura no arquivo HEX.\n");
            goto invalido;
        }
        if(ch==EOF && usados==0) break;
        if(ch!=EOF && (++tamanho>max_bytes || ch=='\0')){
            printf("Arquivo HEX muito grande ou invalido.\n");
            goto invalido;
        }
        if(ch!=EOF && ch!='\n'){
            if(usados==sizeof linha-1){
                printf("Linha %u muito longa.\n",nl+1);
                goto invalido;
            }
            linha[usados++]=(char)ch;
            continue;
        }
        linha[usados]='\0';
        usados=0;
        char *c=strpbrk(linha,"#;"), *tok;
        nl++;
        if(c) *c='\0';
        if((c=strstr(linha,"//"))!=NULL) *c='\0';
        for(tok=strtok(linha," \t\r\n,");tok;tok=strtok(NULL," \t\r\n,")){
            if(tok[0]=='@'){
                if(!ler_hex32(tok+1,&e) || e>VRAM_FIM || (e&3u)!=0){
                    printf("Linha %u: endereco invalido.\n",nl);
                    goto invalido;
                }
                continue;
            }
            uint32_t w;
            if(!ler_hex32(tok,&w) || n>=max_palavras){
                printf("Linha %u: palavra invalida ou limite de palavras excedido.\n",nl);
                goto invalido;
            }
            if(!ram_escrever(e,w)){
                printf("Linha %u: endereco 0x%08X fora da RAM/VRAM.\n",nl,e);
                goto invalido;
            }
            e+=4u; n++;
        }
    }
    fclose(f);
    printf("%u palavras carregadas de '%s'.\n",n,arquivo);
    return n>0;

invalido:
    fclose(f);
    ram_limpar();
    return false;
}

bool programa_exportar_hex(const char *arquivo,const char *titulo){
    FILE *f=fopen(arquivo,"w");
    if(!f){ printf("Nao foi possivel criar '%s'.\n",arquivo); return false; }
    fprintf(f,"# %s\n# Simulador RISC-V RV32I - Grupo 7 (MAX)\n",titulo);
    fprintf(f,"# Formato: '@endereco' (hex) seguido de palavras de 32 bits em hex; '#' inicia comentario.\n");
    for(int r=0;r<n_regioes;r++){
        fprintf(f,"\n@%08X   # %s\n",regioes[r].inicio,regioes[r].nome);
        for(uint32_t e=regioes[r].inicio;e<regioes[r].fim;e+=4u){
            uint32_t w=0; ram_ler(e,&w);
            if(regioes[r].codigo){
                Instrucao i; char txt[64]="(dado)";
                if(decodificar(w,&i)){ i.pc=e; desmontar(&i,txt,sizeof txt); }
                fprintf(f,"%08X   # %05X: %s\n",w,e,txt);
            } else fprintf(f,"%08X   # %05X: '%c'\n",w,e,(w>=32u && w<127u)?(int)w:'.');
        }
    }
    fclose(f);
    printf("Programa exportado para '%s'.\n",arquivo);
    return true;
}
