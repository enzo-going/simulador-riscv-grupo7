#ifndef CPU_H
#define CPU_H
#include <stdint.h>
#include <stdbool.h>

#define NUM_REGISTRADORES 32

/* Enderecos pre-definidos na RAM principal (mapa completo em barramento.h) */
#define ENDERECO_RESET        0x00000000u  /* PC apos o reset: inicio do programa */
#define ENDERECO_INTERRUPCAO  0x00001000u  /* trecho fixo da RAM com a rotina de interrupcao */
#define TOPO_PILHA            0x0007FFF0u  /* valor inicial de sp (x2): fim da RAM principal */

typedef enum {
    OP_INVALIDA=0,
    OP_ADD, OP_SUB, OP_SLL, OP_SLT, OP_SLTU, OP_XOR, OP_SRL, OP_SRA, OP_OR, OP_AND,    /* Tipo R */
    OP_ADDI, OP_SLTI, OP_SLTIU, OP_XORI, OP_ORI, OP_ANDI, OP_SLLI, OP_SRLI, OP_SRAI,   /* Tipo I */
    OP_LW, OP_SW,                                                                      /* Memoria */
    OP_BEQ, OP_BNE, OP_BLT, OP_BGE, OP_BLTU, OP_BGEU,                                  /* Desvios */
    OP_MAX,                                                                            /* Especial do Grupo 7 */
    OP_LUI, OP_AUIPC, OP_JAL, OP_JALR, OP_FENCE, OP_ECALL, OP_EBREAK,                  /* Restante da base RV32I */
    OP_MRET                                                                            /* Retorno de interrupcao */
} Operacao;

typedef enum { FORMATO_R, FORMATO_I, FORMATO_S, FORMATO_B, FORMATO_U, FORMATO_J, FORMATO_INVALIDO } Formato;

/* Sinais gerados pela unidade de controle (caminho de dados de ciclo unico, figura 5 do enunciado) */
typedef struct {
    bool reg_write;   /* RegWrite: grava o resultado em rd */
    bool alu_src;     /* ALUSrc: 2o operando da ULA e o imediato (1) ou rs2 (0) */
    bool mem_read;    /* MemRead: le a memoria de dados */
    bool mem_write;   /* MemWrite: escreve na memoria de dados */
    bool mem_to_reg;  /* MemtoReg: o valor gravado em rd vem da memoria */
    bool branch;      /* Branch: desvio condicional */
    bool jump;        /* Jump: salto incondicional (JAL/JALR) */
} SinaisControle;

typedef struct {
    uint32_t bruto;
    uint32_t pc;          /* endereco da propria instrucao */
    uint32_t opcode;
    uint8_t rd, rs1, rs2, funct3, funct7;
    int32_t imediato;
    Operacao operacao;
    Formato formato;
    SinaisControle controle;
    const char *nome;
    const char *categoria;
} Instrucao;

typedef struct {
    uint32_t registradores[NUM_REGISTRADORES];
    uint32_t pc;
    /* Interrupcao: subconjunto minimo dos registradores de maquina do RISC-V */
    uint32_t mtvec;       /* endereco da rotina de tratamento */
    uint32_t mepc;        /* PC salvo para o retorno (MRET) */
    uint32_t mcause;      /* origem da ultima interrupcao */
    bool mie;             /* interrupcoes habilitadas */
    bool em_interrupcao;
    uint64_t instrucoes_executadas;
    uint32_t interrupcoes_atendidas;
    bool halted;
    const char *motivo_parada;
} CPU;

void cpu_inicializar(CPU *cpu);
void cpu_reset(CPU *cpu);
void cpu_solicitar_interrupcao(CPU *cpu);
bool cpu_buscar_instrucao(CPU *cpu, uint32_t *instrucao);
bool cpu_step(CPU *cpu, bool mostrar);
uint64_t cpu_executar(CPU *cpu, uint64_t limite, bool mostrar);
void cpu_mostrar_estado(const CPU *cpu);
uint32_t cpu_ler_reg(const CPU *cpu, uint8_t indice);
void cpu_escrever_reg(CPU *cpu, uint8_t indice, uint32_t valor);
const char *cpu_nome_reg(uint8_t indice);
#endif
