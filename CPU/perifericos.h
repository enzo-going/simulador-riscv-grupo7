#ifndef PERIFERICOS_H
#define PERIFERICOS_H
#include <stdint.h>
#include <stdbool.h>

/* Registradores dos perifericos, mapeados na faixa 0x9FC00-0x9FFFF */
#define ES_TECLADO_STATUS  0x0009FC00u   /* leitura: 1 = ha tecla disponivel */
#define ES_TECLADO_DADO    0x0009FC04u   /* leitura: codigo ASCII da tecla (a leitura limpa o status) */
#define ES_VIDEO_CONTROLE  0x0009FC08u   /* escrita: pede a exibicao imediata da VRAM */
#define ES_CONTADOR        0x0009FC0Cu   /* leitura: instrucoes executadas (32 bits baixos) */

#define TECLA_INTERRUPCAO 'i'            /* tecla que gera interrupcao externa ('i' ou 'I') */
#define TECLA_PAUSA 27                   /* ESC pausa a execucao continua */

/* Tela de texto na VRAM: cada palavra de 32 bits e uma celula; o byte menos significativo e o ASCII */
#define VIDEO_COLUNAS 40
#define VIDEO_LINHAS  12

typedef struct {
    uint32_t intervalo_vram;   /* N: a VRAM e enviada ao terminal a cada N instrucoes (0 = desligado) */
    bool teclado_ativo;        /* le o teclado real durante a execucao */
    bool mostrar_eventos;      /* imprime interrupcoes e retornos */
} ConfigES;

extern ConfigES config_es;

void perifericos_reset(void);
bool perifericos_ler(uint32_t endereco, uint32_t *valor);
bool perifericos_escrever(uint32_t endereco, uint32_t valor);
void perifericos_tecla(int codigo);                 /* tecla do teclado real ou simulada */
void perifericos_apos_instrucao(uint64_t total);    /* chamado pela CPU ao fim de cada instrucao */
bool perifericos_pausa_solicitada(void);
void video_mostrar(uint64_t total, bool forcar);    /* E/S programada: VRAM -> terminal */
#endif
