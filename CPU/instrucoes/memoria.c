#include "memoria.h"
#include "../registradores.h"
#include "../mmu.h"

/* LW/SW: a ULA calcula o endereco (rs1 + imediato) e o acesso segue pela MMU/cache ate o barramento.
   O barramento decide se o endereco e RAM, VRAM ou E/S mapeada (ver barramento.c). */
bool executar_memoria(CPU *cpu, const Instrucao *i) {

    uint32_t endereco=registrador_ler(cpu,i->rs1)+(uint32_t)i->imediato;

    if(i->controle.mem_read) {
        uint32_t valor;
        if(!mmu_ler(endereco,&valor)) return false;
        registrador_escrever(cpu,i->rd,valor);     /* MemtoReg: valor lido vai para rd */
        return true;
    }
    if(i->controle.mem_write) return mmu_escrever(endereco,registrador_ler(cpu,i->rs2));

    return false;
}
