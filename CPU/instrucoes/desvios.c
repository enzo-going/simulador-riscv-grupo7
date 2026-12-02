#include "desvios.h"
#include "../registradores.h"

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

        default:return false;
        
    }if(*tomado) cpu->pc=(uint32_t)((int64_t)cpu->pc+i->imediato);

    return true;
}
