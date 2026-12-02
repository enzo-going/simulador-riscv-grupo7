#include <stdio.h>
#include "decodificador.h"

static int32_t sinal(uint32_t valor, unsigned bits) {
    uint32_t mascara = 1u << (bits-1u);
    return (int32_t)((valor ^ mascara) - mascara);
}
static void definir(Instrucao *i, Operacao op, const char *nome, const char *cat) { i->operacao=op; i->nome=nome; i->categoria=cat; }

/* Unidade de controle: gera os sinais do caminho de dados a partir da instrucao decodificada */
static void gerar_controle(Instrucao *i) {
    SinaisControle s={0};
    switch(i->formato) {
    case FORMATO_R: s.reg_write=true; break;
    case FORMATO_I: s.reg_write=true; s.alu_src=true; break;
    case FORMATO_S: s.alu_src=true; s.mem_write=true; break;
    case FORMATO_B: s.branch=true; break;
    case FORMATO_U: s.reg_write=true; s.alu_src=true; break;
    case FORMATO_J: s.reg_write=true; s.jump=true; break;
    default: break;
    }
    if(i->operacao==OP_LW) { s.mem_read=true; s.mem_to_reg=true; }
    if(i->operacao==OP_JALR) s.jump=true;
    if(i->operacao==OP_FENCE || i->operacao==OP_ECALL || i->operacao==OP_EBREAK || i->operacao==OP_MRET) {
        SinaisControle nenhum={0}; s=nenhum;
    }
    i->controle=s;
}

bool decodificar(uint32_t b, Instrucao *i) {
    *i=(Instrucao){0}; i->bruto=b; i->opcode=b&0x7Fu;
    i->rd=(b>>7)&31u; i->funct3=(b>>12)&7u; i->rs1=(b>>15)&31u; i->rs2=(b>>20)&31u; i->funct7=(b>>25)&0x7Fu;
 switch(i->opcode) {
    case 0x33: /* Tipo R */
        i->formato=FORMATO_R;
        switch(i->funct3) {
        case 0: if(i->funct7==0) definir(i,OP_ADD,"ADD","ARITMETICA"); else if(i->funct7==0x20) definir(i,OP_SUB,"SUB","ARITMETICA"); break;
        case 1: if(i->funct7==0) definir(i,OP_SLL,"SLL","LOGICA"); break;
        case 2: if(i->funct7==0) definir(i,OP_SLT,"SLT","COMPARACAO"); break;
        case 3: if(i->funct7==0) definir(i,OP_SLTU,"SLTU","COMPARACAO"); break;
        case 4: if(i->funct7==0) definir(i,OP_XOR,"XOR","LOGICA"); break;
        case 5: if(i->funct7==0) definir(i,OP_SRL,"SRL","LOGICA"); else if(i->funct7==0x20) definir(i,OP_SRA,"SRA","LOGICA"); break;
        case 6: if(i->funct7==0) definir(i,OP_OR,"OR","LOGICA"); break;
        case 7: if(i->funct7==0) definir(i,OP_AND,"AND","LOGICA"); break;
        } break;

    case 0x13: /* Tipo I aritmetico/logico */
        i->formato=FORMATO_I; i->imediato=sinal(b>>20,12);
        switch(i->funct3) {
        case 0: definir(i,OP_ADDI,"ADDI","ARITMETICA"); break;
        case 2: definir(i,OP_SLTI,"SLTI","COMPARACAO"); break;
        case 3: definir(i,OP_SLTIU,"SLTIU","COMPARACAO"); break;
        case 4: definir(i,OP_XORI,"XORI","LOGICA"); break;
        case 6: definir(i,OP_ORI,"ORI","LOGICA"); break;
        case 7: definir(i,OP_ANDI,"ANDI","LOGICA"); break;
        case 1: if(i->funct7==0) { i->imediato=(int32_t)((b>>20)&31u); definir(i,OP_SLLI,"SLLI","LOGICA"); } break;
        case 5: if(i->funct7==0) { i->imediato=(int32_t)((b>>20)&31u); definir(i,OP_SRLI,"SRLI","LOGICA"); } else if(i->funct7==0x20) { i->imediato=(int32_t)((b>>20)&31u); definir(i,OP_SRAI,"SRAI","LOGICA"); } break;
        } break;

    case 0x03: /* LW */
        i->formato=FORMATO_I; i->imediato=sinal(b>>20,12); if(i->funct3==2) definir(i,OP_LW,"LW","MEMORIA"); break;

    case 0x23: /* SW */
        i->formato=FORMATO_S; i->imediato=sinal(((b>>25)<<5)|((b>>7)&31u),12); if(i->funct3==2) definir(i,OP_SW,"SW","MEMORIA"); break;

    case 0x63: /* Tipo B */
        i->formato=FORMATO_B;
        i->imediato=sinal((((b>>31)&1u)<<12)|(((b>>7)&1u)<<11)|(((b>>25)&0x3Fu)<<5)|(((b>>8)&0xFu)<<1),13);
        switch(i->funct3) { case 0:definir(i,OP_BEQ,"BEQ","DESVIO");break; case 1:definir(i,OP_BNE,"BNE","DESVIO");break; case 4:definir(i,OP_BLT,"BLT","DESVIO");break; case 5:definir(i,OP_BGE,"BGE","DESVIO");break; case 6:definir(i,OP_BLTU,"BLTU","DESVIO");break; case 7:definir(i,OP_BGEU,"BGEU","DESVIO");break; }
        break;

    case 0x0B: /* MAX (Grupo 7): instrucao customizada, formato R, opcode custom-0, funct3=000, funct7=0000000 */
        i->formato=FORMATO_R; if(i->funct3==0 && i->funct7==0) definir(i,OP_MAX,"MAX","ESPECIAL"); break;

    case 0x37: /* LUI: rd = imediato << 12 */
        i->formato=FORMATO_U; i->imediato=(int32_t)(b&0xFFFFF000u); definir(i,OP_LUI,"LUI","ARITMETICA"); break;

    case 0x17: /* AUIPC: rd = PC + (imediato << 12) */
        i->formato=FORMATO_U; i->imediato=(int32_t)(b&0xFFFFF000u); definir(i,OP_AUIPC,"AUIPC","ARITMETICA"); break;

    case 0x6F: /* JAL: imediato Tipo J espalhado pela palavra */
        i->formato=FORMATO_J;
        i->imediato=sinal((((b>>31)&1u)<<20)|(((b>>12)&0xFFu)<<12)|(((b>>20)&1u)<<11)|(((b>>21)&0x3FFu)<<1),21);
        definir(i,OP_JAL,"JAL","SALTO"); break;

    case 0x67: /* JALR */
        i->formato=FORMATO_I; i->imediato=sinal(b>>20,12); if(i->funct3==0) definir(i,OP_JALR,"JALR","SALTO"); break;

    case 0x0F: /* FENCE / FENCE.I: sem efeito no simulador sequencial */
        i->formato=FORMATO_I;
        if(i->funct3==0) definir(i,OP_FENCE,"FENCE","SISTEMA"); else if(i->funct3==1) definir(i,OP_FENCE,"FENCE.I","SISTEMA");
        break;

    case 0x73: /* SYSTEM */
        i->formato=FORMATO_I;
        if(b==0x00000073u) definir(i,OP_ECALL,"ECALL","SISTEMA");
        else if(b==0x00100073u) definir(i,OP_EBREAK,"EBREAK","SISTEMA");
        else if(b==0x30200073u) definir(i,OP_MRET,"MRET","INTERRUPCAO");
        break;
    default: break;
    }

   if(i->operacao==OP_INVALIDA) { i->nome="INVALIDA"; i->categoria="DESCONHECIDA"; return false; }
    gerar_controle(i);
    return true;
}

/* Desmontador: transforma a instrucao decodificada em texto assembly (usa nomes ABI dos registradores) */
void desmontar(const Instrucao *i, char *s, size_t n) {
    const char *rd=cpu_nome_reg(i->rd), *rs1=cpu_nome_reg(i->rs1), *rs2=cpu_nome_reg(i->rs2);
    switch(i->formato) {
    case FORMATO_R: snprintf(s,n,"%s %s, %s, %s",i->nome,rd,rs1,rs2); break;
    case FORMATO_I:
        if(i->operacao==OP_LW || i->operacao==OP_JALR) snprintf(s,n,"%s %s, %d(%s)",i->nome,rd,(int)i->imediato,rs1);
        else if(i->controle.reg_write) snprintf(s,n,"%s %s, %s, %d",i->nome,rd,rs1,(int)i->imediato);
        else snprintf(s,n,"%s",i->nome);
        break;
    case FORMATO_S: snprintf(s,n,"%s %s, %d(%s)",i->nome,rs2,(int)i->imediato,rs1); break;
    case FORMATO_B: snprintf(s,n,"%s %s, %s, 0x%X",i->nome,rs1,rs2,(unsigned)(i->pc+(uint32_t)i->imediato)); break;
    case FORMATO_U: snprintf(s,n,"%s %s, 0x%X",i->nome,rd,(unsigned)((uint32_t)i->imediato>>12)); break;
    case FORMATO_J: snprintf(s,n,"%s %s, 0x%X",i->nome,rd,(unsigned)(i->pc+(uint32_t)i->imediato)); break;
    default: snprintf(s,n,"%s",i->nome); break;
    }
}
