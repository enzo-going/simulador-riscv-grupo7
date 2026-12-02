#include "aritmeticas.h"
#include "../ula.h"
#include "../registradores.h"

bool executar_aritmetica(CPU *cpu, const Instrucao *i) {

    uint32_t a=registrador_ler(cpu,i->rs1), b=(i->formato==FORMATO_R)?registrador_ler(cpu,i->rs2):(uint32_t)i->imediato;
    registrador_escrever(cpu,i->rd,ula_executar(i->operacao,a,b)); 
    
    return true;
}
