#if !defined(_WIN32) && !defined(_POSIX_C_SOURCE)
#define _POSIX_C_SOURCE 200809L
#endif
#include <stdio.h>
#include <string.h>
#include <inttypes.h>
#include "perifericos.h"
#include "barramento.h"

/* Acesso ao teclado real sem bloquear a simulacao */
#ifdef _WIN32
#include <conio.h>
#include <io.h>
static bool terminal_interativo(void){ return _isatty(_fileno(stdin))!=0; }
static bool tecla_pressionada(void){ return _kbhit()!=0; }
static int tecla_ler(void){ return _getch(); }
#else
#include <unistd.h>
#include <sys/select.h>
static bool terminal_interativo(void){ return isatty(fileno(stdin))!=0; }
static bool tecla_pressionada(void){ fd_set f; struct timeval t={0,0}; FD_ZERO(&f); FD_SET(0,&f); return select(1,&f,NULL,NULL,&t)>0; }
static int tecla_ler(void){ return getchar(); }
#endif

ConfigES config_es={200,true,true};   /* N = 200 instrucoes (definido pelo grupo) */

static uint32_t teclado_status, teclado_dado;
static bool pausa, pedido_video;
static uint64_t contador_instrucoes;
static int interativo=-1;
static uint32_t tela_anterior[VIDEO_LINHAS*VIDEO_COLUNAS];
static bool tela_valida;

void perifericos_reset(void){
    teclado_status=teclado_dado=0; pausa=pedido_video=false; contador_instrucoes=0; tela_valida=false;
}

bool perifericos_ler(uint32_t e,uint32_t *v){
    switch(e){
    case ES_TECLADO_STATUS: *v=teclado_status; break;
    case ES_TECLADO_DADO:   *v=teclado_dado; teclado_status=0; break;
    case ES_CONTADOR:       *v=(uint32_t)contador_instrucoes; break;
    default:                *v=0; break;            /* registradores livres leem zero */
    }
    return true;
}

bool perifericos_escrever(uint32_t e,uint32_t v){
    (void)v;
    if(e==ES_VIDEO_CONTROLE) pedido_video=true;     /* exibida ao fim da instrucao atual */
    return true;                                    /* demais registradores ignoram escrita */
}

/* Controlador de teclado: guarda a tecla no registrador de dados e, se for a tecla
   de interrupcao, coloca o pedido na linha de interrupcao do barramento. */
void perifericos_tecla(int c){
    if(c==TECLA_PAUSA){ pausa=true; return; }
    teclado_dado=(uint32_t)(c&0xFF); teclado_status=1;
    if(c==TECLA_INTERRUPCAO || c==TECLA_INTERRUPCAO-32) barramento_pedir_interrupcao(IRQ_TECLADO);
}

bool perifericos_pausa_solicitada(void){ bool p=pausa; pausa=false; return p; }

void perifericos_apos_instrucao(uint64_t total){
    contador_instrucoes=total;
    if(config_es.teclado_ativo && (total&255u)==0u){            /* consulta o teclado a cada 256 instrucoes */
        if(interativo<0) interativo=terminal_interativo()?1:0;
        if(interativo==1) while(tecla_pressionada()) perifericos_tecla(tecla_ler());
    }
    if(pedido_video){ pedido_video=false; video_mostrar(total,true); }
    else if(config_es.intervalo_vram && total%config_es.intervalo_vram==0u) video_mostrar(total,false);
}

/* E/S programada: o controlador de video le a VRAM pelo barramento e envia os caracteres ASCII ao terminal.
   Para nao poluir o terminal, a tela so e reenviada quando o conteudo mudou (ou quando forcado). */
void video_mostrar(uint64_t total,bool forcar){
    static uint32_t tela[VIDEO_LINHAS*VIDEO_COLUNAS];
    int ultima=-1;
    for(int k=0;k<VIDEO_LINHAS*VIDEO_COLUNAS;k++){
        uint32_t v=0;
        barramento_ler(VRAM_INICIO+(uint32_t)k*4u,&v);
        tela[k]=v&0xFFu;
        if(tela[k]>32u && tela[k]<127u) ultima=k/VIDEO_COLUNAS;
    }
    if(!forcar && tela_valida && memcmp(tela,tela_anterior,sizeof tela)==0) return;
    memcpy(tela_anterior,tela,sizeof tela); tela_valida=true;
    if(ultima<0 && !forcar) return;

    printf("\n[E/S PROGRAMADA] VRAM 0x%05X apos %" PRIu64 " instrucoes:\n+",(unsigned)VRAM_INICIO,total);
    for(int c=0;c<VIDEO_COLUNAS;c++) putchar('-');
    printf("+\n");
    for(int l=0;l<=ultima;l++){
        putchar('|');
        for(int c=0;c<VIDEO_COLUNAS;c++){ uint32_t ch=tela[l*VIDEO_COLUNAS+c]; putchar((ch>=32u && ch<127u)?(int)ch:' '); }
        printf("|\n");
    }
    putchar('+');
    for(int c=0;c<VIDEO_COLUNAS;c++) putchar('-');
    printf("+\n");
}
