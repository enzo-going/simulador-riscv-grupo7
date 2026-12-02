#include "memoria.h"
#include "../registradores.h"


bool executar_memoria(CPU *cpu, const Instrucao *i) {

    uint32_t base=registrador_ler(cpu,i->rs1), endereco=base+(uint32_t)i->imediato;
    
    if((endereco&3u)!=0 || endereco/4u>=TAM_MEMORIA) return false;
    if(i->operacao==OP_LW) registrador_escrever(cpu,i->rd,cpu->memoria[endereco/4u]);

    else if(i->operacao==OP_SW) cpu->memoria[endereco/4u]=registrador_ler(cpu,i->rs2);
    else return false;
    
    return true;
}
