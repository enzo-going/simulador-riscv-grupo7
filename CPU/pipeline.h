#ifndef PIPELINE_H
#define PIPELINE_H
#include <stdint.h>
#include <stdbool.h>
#include "cpu.h"

/* Modelo de temporizacao de um pipeline classico de 5 estagios (IF, ID, EX, MEM, WB),
   aplicado sobre as instrucoes realmente executadas. Considera adiantamento (forwarding),
   1 bolha por dependencia load-use e 2 ciclos descartados por desvio tomado (resolvido em EX). */
#define PIPELINE_ESTAGIOS     5
#define TEMPO_CICLO_UNICO_PS  800   /* IF 200 + ID 100 + EX 200 + MEM 200 + WB 100 */
#define TEMPO_ESTAGIO_PS      200   /* estagio mais lento define o ciclo do pipeline */

typedef struct {
    uint64_t instrucoes, bolhas_load_use, descartes_desvio;
    Instrucao anterior;
    bool tem_anterior;
    Instrucao janela[PIPELINE_ESTAGIOS];   /* ultimas instrucoes (0 = mais recente) */
} Pipeline;

extern Pipeline pipeline;

void pipeline_reset(void);
void pipeline_registrar(const Instrucao *i, bool desvio_tomado);
uint64_t pipeline_ciclos(void);
void pipeline_relatorio(void);
void pipeline_mostrar_estagios(void);
#endif
