#include "desvios.h"
#include "../registradores.h"

/* Desvios condicionais (Tipo B) e saltos (JAL/JALR).
   O alvo e sempre calculado a partir do PC da propria instrucao (i->pc). */
bool executar_desvio(CPU *cpu, const Instrucao *i, bool *tomado) {

    uint32_t a=registrador_ler(cpu,i->rs1), b=registrador_ler(cpu,i->rs2); *tomado=false;

    switch(i->operacao) {

        case OP_BEQ:*tomado=(a==b);break; case OP_BNE:*tomado=(a!=b);
        break;

        case OP_BLT:*tomado=((int32_t)a<(int32_t)b);
        break;

        case OP_BGE:*tomado=((int32_t)a>=(int32_t)b);
        break;

        case OP_BLTU:*tomado=(a<b);break; case OP_BGEU:*tomado=(a>=b);
        break;

        case OP_JAL:   /* rd = PC + 4; PC = PC + imediato */
            registrador_escrever(cpu,i->rd,i->pc+4u); cpu->pc=i->pc+(uint32_t)i->imediato; *tomado=true;
            return true;

        case OP_JALR: { /* rd = PC + 4; PC = (rs1 + imediato) com o bit 0 zerado */
            uint32_t destino=(a+(uint32_t)i->imediato)&~1u;
            registrador_escrever(cpu,i->rd,i->pc+4u); cpu->pc=destino; *tomado=true;
            return true;
        }

        default:return false;

    }if(*tomado) cpu->pc=i->pc+(uint32_t)i->imediato;

    return true;
}
