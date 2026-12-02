#include "ula.h"
uint32_t ula_executar(Operacao op, uint32_t a, uint32_t b) {
    unsigned sh=b&31u;
    switch(op) {
    case OP_ADD: case OP_ADDI: case OP_LUI: case OP_AUIPC: return a+b;
    case OP_SUB: return a-b;
    case OP_SLL: case OP_SLLI: return a<<sh;
    case OP_SLT: case OP_SLTI: return (int32_t)a < (int32_t)b;
    case OP_SLTU: case OP_SLTIU: return a < b;
    case OP_XOR: case OP_XORI: return a^b;
    case OP_SRL: case OP_SRLI: return a>>sh;
    case OP_SRA: case OP_SRAI:
        if(sh==0) return a;
        return (a>>sh) | ((a&0x80000000u) ? (~0u << (32u-sh)) : 0u);
    case OP_OR: case OP_ORI: return a|b;
    case OP_AND: case OP_ANDI: return a&b;
    case OP_MAX: return (int32_t)a >= (int32_t)b ? a : b;   /* Grupo 7: maior valor COM SINAL */
    default: return 0;
    }
}
