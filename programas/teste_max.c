/*
 * Programa de teste em C (referencia de alto nivel do programas/teste_max.hex).
 *
 * Pode ser colado no Compiler Explorer (https://godbolt.org) com o compilador
 * "RISC-V (32-bits) gcc" e as opcoes  -O1 -march=rv32i -mabi=ilp32
 * para comparar o assembly gerado com o listado em teste_max.hex.
 *
 * A instrucao MAX do Grupo 7 e customizada (opcode custom-0 = 0x0B), por isso
 * e emitida com a diretiva .insn do montador GNU.
 */
#define VRAM            ((volatile unsigned int *)0x80000)   /* 1 caractere por palavra */
#define TECLADO_STATUS  (*(volatile unsigned int *)0x9FC00)
#define TECLADO_DADO    (*(volatile unsigned int *)0x9FC04)
#define VIDEO_CONTROLE  (*(volatile unsigned int *)0x9FC08)
#define COLUNAS 40

static inline int max_g7(int a, int b) {
    int r;
    __asm__ volatile(".insn r 0x0B, 0, 0, %0, %1, %2" : "=r"(r) : "r"(a), "r"(b));
    return r;
}

static volatile unsigned int *escreve_texto(const char *s, volatile unsigned int *pos) {
    while (*s) *pos++ = (unsigned char)*s++;
    return pos;
}

static void escreve_num(int valor, volatile unsigned int *pos) {   /* 0 a 99 */
    int dezenas = 0;
    while (valor >= 10) { valor -= 10; dezenas++; }
    pos[0] = '0' + dezenas;
    pos[1] = '0' + valor;
}

int vetor[8];
int resultado_max, resultado_soma;
volatile int contador_interrupcoes;   /* atualizado pela rotina de interrupcao em 0x1000 */

int main(void) {
    static const int valores[8] = {7, -3, 42, 15, -8, 23, 0, 11};
    escreve_texto("SIMULADOR RISC-V RV32I - GRUPO 7 (MAX)", VRAM + 0 * COLUNAS);
    escreve_texto("INTERRUPCOES (TECLA I): 0", VRAM + 5 * COLUNAS);
    escreve_texto("TECLE I = INTERROMPER | Q = SAIR", VRAM + 7 * COLUNAS);

    for (int i = 0; i < 8; i++) vetor[i] = valores[i];          /* SW */

    int maior = vetor[0], soma = 0;
    for (int i = 0; i < 8; i++) {                                 /* LW, MAX, ADD, BLT */
        maior = max_g7(maior, vetor[i]);
        soma += vetor[i];
    }
    resultado_max = maior;                                        /* 42 */
    resultado_soma = soma;                                        /* 87 */

    escreve_num(maior, escreve_texto("MAIOR VALOR (MAX) = ", VRAM + 2 * COLUNAS));
    escreve_num(soma,  escreve_texto("SOMA DO VETOR     = ", VRAM + 3 * COLUNAS));
    VIDEO_CONTROLE = 0;                                           /* mostra a VRAM agora */

    for (;;) {                                                    /* E/S por consulta ao teclado */
        while (TECLADO_STATUS == 0) { }
        unsigned int tecla = TECLADO_DADO;
        if (tecla == 'q' || tecla == 'Q') break;
    }
    VIDEO_CONTROLE = 0;
    return 0;                                                     /* no simulador: EBREAK */
}
