#include "decodificador.h"

static int32_t sinal(uint32_t valor, unsigned bits) {
    uint32_t mascara = 1u << (bits-1u);
    return (int32_t)((valor ^ mascara) - mascara);
}
static void definir(Instrucao *i, Operacao op, const char *nome, const char *cat) { i->operacao=op; i->nome=nome; i->categoria=cat; }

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

    case 0x0B: /* MAX customizado: formato R, opcode custom-0, funct3=0, funct7=0 */
        i->formato=FORMATO_R; if(i->funct3==0 && i->funct7==0) definir(i,OP_MAX,"MAX","ESPECIAL"); break;
    default: break;
    }
    
   if(i->operacao==OP_INVALIDA) { i->nome="INVALIDA"; i->categoria="DESCONHECIDA"; return false; }
    return true;
}
