#ifndef MONTADOR_H
#define MONTADOR_H
#include <stdint.h>

/* Mini montador: gera o codigo de maquina RV32I (32 bits) a partir dos campos de cada formato.
   Usado pelos testes automaticos e para montar os programas de exemplo. */
static inline uint32_t enc_r(uint32_t f7,uint32_t rs2,uint32_t rs1,uint32_t f3,uint32_t rd,uint32_t op){ return (f7<<25)|(rs2<<20)|(rs1<<15)|(f3<<12)|(rd<<7)|op; }
static inline uint32_t enc_i(int32_t imm,uint32_t rs1,uint32_t f3,uint32_t rd,uint32_t op){ return (((uint32_t)imm&0xFFFu)<<20)|(rs1<<15)|(f3<<12)|(rd<<7)|op; }
static inline uint32_t enc_s(int32_t imm,uint32_t rs2,uint32_t rs1,uint32_t f3,uint32_t op){ uint32_t v=(uint32_t)imm&0xFFFu; return ((v>>5)<<25)|(rs2<<20)|(rs1<<15)|(f3<<12)|((v&31u)<<7)|op; }
static inline uint32_t enc_b(int32_t imm,uint32_t rs2,uint32_t rs1,uint32_t f3){ uint32_t v=(uint32_t)imm&0x1FFFu; return (((v>>12)&1u)<<31)|(((v>>5)&0x3Fu)<<25)|(rs2<<20)|(rs1<<15)|(f3<<12)|(((v>>1)&0xFu)<<8)|(((v>>11)&1u)<<7)|0x63u; }
static inline uint32_t enc_u(uint32_t imm20,uint32_t rd,uint32_t op){ return ((imm20&0xFFFFFu)<<12)|(rd<<7)|op; }
static inline uint32_t enc_j(int32_t imm,uint32_t rd){ uint32_t v=(uint32_t)imm&0x1FFFFFu; return (((v>>20)&1u)<<31)|(((v>>1)&0x3FFu)<<21)|(((v>>11)&1u)<<20)|(((v>>12)&0xFFu)<<12)|(rd<<7)|0x6Fu; }

/* Mnemonicos: tipo R (rd, rs1, rs2) */
#define ADD(rd,a,b)    enc_r(0x00,b,a,0,rd,0x33)
#define SUB(rd,a,b)    enc_r(0x20,b,a,0,rd,0x33)
#define SLL(rd,a,b)    enc_r(0x00,b,a,1,rd,0x33)
#define SLT(rd,a,b)    enc_r(0x00,b,a,2,rd,0x33)
#define SLTU(rd,a,b)   enc_r(0x00,b,a,3,rd,0x33)
#define XOR(rd,a,b)    enc_r(0x00,b,a,4,rd,0x33)
#define SRL(rd,a,b)    enc_r(0x00,b,a,5,rd,0x33)
#define SRA(rd,a,b)    enc_r(0x20,b,a,5,rd,0x33)
#define OR(rd,a,b)     enc_r(0x00,b,a,6,rd,0x33)
#define AND(rd,a,b)    enc_r(0x00,b,a,7,rd,0x33)
#define MAX(rd,a,b)    enc_r(0x00,b,a,0,rd,0x0B)   /* Grupo 7: opcode custom-0 */
/* tipo I (rd, rs1, imediato) */
#define ADDI(rd,a,i)   enc_i(i,a,0,rd,0x13)
#define SLTI(rd,a,i)   enc_i(i,a,2,rd,0x13)
#define SLTIU(rd,a,i)  enc_i(i,a,3,rd,0x13)
#define XORI(rd,a,i)   enc_i(i,a,4,rd,0x13)
#define ORI(rd,a,i)    enc_i(i,a,6,rd,0x13)
#define ANDI(rd,a,i)   enc_i(i,a,7,rd,0x13)
#define SLLI(rd,a,s)   enc_i((s)&31,a,1,rd,0x13)
#define SRLI(rd,a,s)   enc_i((s)&31,a,5,rd,0x13)
#define SRAI(rd,a,s)   enc_i(0x400|((s)&31),a,5,rd,0x13)
/* memoria: LW rd, imm(rs1) / SW rs2, imm(rs1) */
#define LW(rd,i,a)     enc_i(i,a,2,rd,0x03)
#define SW(b,i,a)      enc_s(i,b,a,2,0x23)
/* desvios (rs1, rs2, deslocamento em bytes) */
#define BEQ(a,b,o)     enc_b(o,b,a,0)
#define BNE(a,b,o)     enc_b(o,b,a,1)
#define BLT(a,b,o)     enc_b(o,b,a,4)
#define BGE(a,b,o)     enc_b(o,b,a,5)
#define BLTU(a,b,o)    enc_b(o,b,a,6)
#define BGEU(a,b,o)    enc_b(o,b,a,7)
/* demais instrucoes */
#define LUI(rd,i20)    enc_u(i20,rd,0x37)
#define AUIPC(rd,i20)  enc_u(i20,rd,0x17)
#define JAL(rd,o)      enc_j(o,rd)
#define JALR(rd,a,i)   enc_i(i,a,0,rd,0x67)
#define ECALL()        0x00000073u
#define EBREAK()       0x00100073u
#define MRET()         0x30200073u

/* Registradores pelos nomes da ABI */
enum { ZERO=0, RA, SP, GP, TP, T0, T1, T2, S0, S1, A0, A1, A2, A3, A4, A5, A6, A7,
       S2, S3, S4, S5, S6, S7, S8, S9, S10, S11, T3, T4, T5, T6 };
#endif
