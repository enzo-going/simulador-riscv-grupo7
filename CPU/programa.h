#ifndef PROGRAMA_H
#define PROGRAMA_H
#include <stdint.h>
#include <stdbool.h>

/* Enderecos usados pelos programas de exemplo (todos dentro da RAM principal) */
#define END_SALVA_ISR    0x000007F0u   /* area onde a rotina padrao salva t0/t1 */
#define END_DADOS        0x00002000u   /* vetor do programa de teste */
#define END_RESULT_MAX   0x00002020u   /* maior valor encontrado com MAX */
#define END_RESULT_SOMA  0x00002024u   /* soma do vetor */
#define END_CONT_INT     0x00002028u   /* contador atualizado pela rotina de interrupcao */
#define END_TEXTOS       0x00003000u   /* textos: 1 caractere ASCII por palavra */
#define END_BENCH        0x00004000u   /* vetor do benchmark */

void programa_carregar_demo_basica(void);
void programa_carregar_teste(void);
void programa_carregar_benchmark(uint32_t tamanho);
void programa_garantir_isr(void);              /* instala a rotina padrao se 0x1000 estiver vazio */
bool programa_carregar_palavras(const uint32_t *palavras, uint32_t quantidade, uint32_t endereco);
bool programa_carregar_hex(const char *arquivo);
bool programa_exportar_hex(const char *arquivo, const char *titulo);
#endif
