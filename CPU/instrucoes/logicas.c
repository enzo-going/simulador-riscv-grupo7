#include "logicas.h"
#include "../ula.h"
#include "../registradores.h"


bool executar_logica(CPU *cpu, const Instrucao *i) {

    uint32_t a=registrador_ler(cpu,i->rs1);
    uint32_t b=i->controle.alu_src?(uint32_t)i->imediato:registrador_ler(cpu,i->rs2);   /* MUX ALUSrc */
    registrador_escrever(cpu,i->rd,ula_executar(i->operacao,a,b));

    return true;
}
