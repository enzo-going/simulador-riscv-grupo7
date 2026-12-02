#include "aritmeticas.h"
#include "../ula.h"
#include "../registradores.h"

bool executar_aritmetica(CPU *cpu, const Instrucao *i) {
    uint32_t a, b;
    if(i->operacao==OP_LUI) a=0u;                  /* LUI:   rd = imediato << 12 */
    else if(i->operacao==OP_AUIPC) a=i->pc;        /* AUIPC: rd = PC + (imediato << 12) */
    else a=registrador_ler(cpu,i->rs1);

    /* MUX ALUSrc: o segundo operando vem do imediato ou de rs2 */
    b=i->controle.alu_src?(uint32_t)i->imediato:registrador_ler(cpu,i->rs2);
    registrador_escrever(cpu,i->rd,ula_executar(i->operacao,a,b));

    return true;
}
