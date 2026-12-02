#ifndef BARRAMENTO_H
#define BARRAMENTO_H
#include <stdint.h>
#include <stdbool.h>

/* Mapa de memoria definido no enunciado */
#define RAM_INICIO        0x00000000u
#define RAM_FIM           0x0007FFFFu   /* RAM principal: programa, dados, pilha, heap */
#define VRAM_INICIO       0x00080000u
#define VRAM_FIM          0x0008FFFFu   /* Video RAM */
#define RESERVADO_INICIO  0x00090000u
#define RESERVADO_FIM     0x0009FBFFu   /* area reservada para expansao futura (acesso gera erro) */
#define ES_INICIO         0x0009FC00u
#define ES_FIM            0x0009FFFFu   /* perifericos de hardware (E/S mapeada) */

/* Linhas do barramento de controle */
#define CTRL_LEITURA  0x1u
#define CTRL_ESCRITA  0x2u

/* Origens de pedido de interrupcao */
#define IRQ_NENHUMA   0u
#define IRQ_SOFTWARE  1u
#define IRQ_TECLADO   2u

typedef struct {
    uint32_t endereco;     /* barramento de enderecos: 32 bits */
    uint32_t dados;        /* barramento de dados: 32 bits */
    uint32_t controle;     /* barramento de controle: permissao de leitura/escrita */
    bool irq;              /* linha de pedido de interrupcao (controle) */
    uint32_t irq_origem;   /* dispositivo que pediu a interrupcao */
    uint64_t leituras, escritas, erros;
} Barramento;

extern Barramento barramento;

void barramento_reset(void);
bool barramento_ler(uint32_t endereco, uint32_t *valor);
bool barramento_escrever(uint32_t endereco, uint32_t valor);
void barramento_pedir_interrupcao(uint32_t origem);
void barramento_limpar_interrupcao(void);
const char *barramento_regiao(uint32_t endereco);
#endif
