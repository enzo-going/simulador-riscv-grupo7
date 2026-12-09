#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "testes.h"
#include "../cpu.h"
#include "../decodificador.h"
#include "../ula.h"
#include "../barramento.h"
#include "../ram.h"
#include "../mmu.h"
#include "../cache.h"
#include "../perifericos.h"
#include "../pipeline.h"
#include "../computador.h"
#include "../programa.h"
#include "../montador.h"

static int ok_total, total;
static CPU c;

static void checar(const char *nome,int ok){ total++; ok_total+=ok?1:0; printf("%-44s %s\n",nome,ok?"OK":"FALHOU"); }
static uint32_t palavra(uint32_t e){ uint32_t v=0; ram_ler(e,&v); return v; }

/* ---------- decodificacao ---------- */
static void verificar(const char *nome,uint32_t codigo,Operacao esperada){
    Instrucao i; char txt[64];
    snprintf(txt,sizeof txt,"DECODIFICA %s",nome);
    checar(txt,decodificar(codigo,&i) && i.operacao==esperada);
}

/* ---------- execucao de uma instrucao (x2 e x3 pre-carregados) ---------- */
static int exec1(uint32_t codigo,uint32_t v2,uint32_t v3){
    uint32_t p[2]={codigo,EBREAK()};
    computador_reset(&c); cpu_escrever_reg(&c,2,v2); cpu_escrever_reg(&c,3,v3);
    programa_carregar_palavras(p,2,0);
    return cpu_step(&c,false);
}
static void testar(const char *nome,uint32_t codigo,uint8_t rd,uint32_t esperado,uint32_t v2,uint32_t v3){
    char txt[128]; int ok=exec1(codigo,v2,v3) && cpu_ler_reg(&c,rd)==esperado;
    snprintf(txt,sizeof txt,"EXEC %s (obtido=%d, esperado=%d)",nome,(int32_t)cpu_ler_reg(&c,rd),(int32_t)esperado);
    checar(txt,ok);
}
static void testar_pc(const char *nome,uint32_t codigo,uint32_t v2,uint32_t v3,uint32_t pc_esperado){
    char txt[64]; int ok=exec1(codigo,v2,v3) && c.pc==pc_esperado;
    snprintf(txt,sizeof txt,"EXEC %s (PC=0x%X)",nome,c.pc);
    checar(txt,ok);
}

static void testes_decodificacao(void){
    printf("\n=== DECODIFICACAO (27 instrucoes obrigatorias + MAX + restante da base) ===\n");
    verificar("ADD",ADD(1,2,3),OP_ADD); verificar("SUB",SUB(1,2,3),OP_SUB); verificar("SLL",SLL(1,2,3),OP_SLL);
    verificar("SLT",SLT(1,2,3),OP_SLT); verificar("SLTU",SLTU(1,2,3),OP_SLTU); verificar("XOR",XOR(1,2,3),OP_XOR);
    verificar("SRL",SRL(1,2,3),OP_SRL); verificar("SRA",SRA(1,2,3),OP_SRA); verificar("OR",OR(1,2,3),OP_OR); verificar("AND",AND(1,2,3),OP_AND);
    verificar("ADDI",ADDI(1,2,1),OP_ADDI); verificar("SLTI",SLTI(1,2,1),OP_SLTI); verificar("SLTIU",SLTIU(1,2,1),OP_SLTIU);
    verificar("XORI",XORI(1,2,1),OP_XORI); verificar("ORI",ORI(1,2,1),OP_ORI); verificar("ANDI",ANDI(1,2,1),OP_ANDI);
    verificar("SLLI",SLLI(1,2,1),OP_SLLI); verificar("SRLI",SRLI(1,2,1),OP_SRLI); verificar("SRAI",SRAI(1,2,1),OP_SRAI);
    verificar("LW",LW(1,0,2),OP_LW); verificar("SW",SW(3,0,2),OP_SW);
    verificar("BEQ",BEQ(1,2,8),OP_BEQ); verificar("BNE",BNE(1,2,8),OP_BNE); verificar("BLT",BLT(1,2,8),OP_BLT);
    verificar("BGE",BGE(1,2,8),OP_BGE); verificar("BLTU",BLTU(1,2,8),OP_BLTU); verificar("BGEU",BGEU(1,2,8),OP_BGEU);
    verificar("MAX (Grupo 7)",MAX(1,2,3),OP_MAX);
    verificar("LUI",LUI(1,0x80),OP_LUI); verificar("AUIPC",AUIPC(1,1),OP_AUIPC); verificar("JAL",JAL(1,8),OP_JAL);
    verificar("JALR",JALR(1,2,0),OP_JALR); verificar("ECALL",ECALL(),OP_ECALL); verificar("EBREAK",EBREAK(),OP_EBREAK);
    verificar("MRET",MRET(),OP_MRET); verificar("FENCE",0x0FF0000Fu,OP_FENCE);
    { Instrucao i; checar("INVALIDA: opcode desconhecido rejeitado",!decodificar(0x0000007Fu,&i)); }
    { Instrucao i; checar("INVALIDA: funct7 errado (MUL da extensao M)",!decodificar(enc_r(0x01,3,2,0,1,0x33),&i)); }
    { Instrucao i; decodificar(SW(3,-100,2),&i); checar("IMEDIATO tipo S negativo (-100)",i.imediato==-100); }
    { Instrucao i; decodificar(SW(3,2047,2),&i); checar("IMEDIATO tipo S maximo (2047)",i.imediato==2047); }
    { Instrucao i; decodificar(BEQ(1,2,-8),&i); checar("IMEDIATO tipo B negativo (-8)",i.imediato==-8); }
    { Instrucao i; decodificar(BNE(1,2,4094),&i); checar("IMEDIATO tipo B maximo (4094)",i.imediato==4094); }
    { Instrucao i; decodificar(JAL(1,-2048),&i); checar("IMEDIATO tipo J negativo (-2048)",i.imediato==-2048); }
    { Instrucao i; decodificar(JAL(1,0xFFFFE),&i); checar("IMEDIATO tipo J grande (1048574)",i.imediato==0xFFFFE); }
    { Instrucao i; decodificar(LW(1,0,2),&i); checar("CONTROLE LW: RegWrite, ALUSrc, MemRead, MemtoReg",i.controle.reg_write && i.controle.alu_src && i.controle.mem_read && i.controle.mem_to_reg && !i.controle.mem_write); }
    { Instrucao i; decodificar(SW(3,0,2),&i); checar("CONTROLE SW: MemWrite sem RegWrite",i.controle.mem_write && !i.controle.reg_write); }
    { Instrucao i; decodificar(BEQ(1,2,8),&i); checar("CONTROLE BEQ: Branch",i.controle.branch && !i.controle.reg_write); }
}

static void testes_execucao(void){
    printf("\n=== EXECUCAO (x2=12, x3=3 salvo indicacao) ===\n");
    testar("ADD",ADD(1,2,3),1,15,12,3); testar("SUB",SUB(1,2,3),1,9,12,3); testar("SLL",SLL(1,2,3),1,96,12,3);
    testar("SLT",SLT(1,3,2),1,1,12,3); testar("SLTU",SLTU(1,3,2),1,1,12,3); testar("XOR",XOR(1,2,3),1,15,12,3);
    testar("SRL",SRL(1,2,3),1,1,12,3); testar("SRA",SRA(1,2,3),1,1,12,3); testar("OR",OR(1,2,3),1,15,12,3); testar("AND",AND(1,2,3),1,0,12,3);
    testar("ADDI",ADDI(1,2,4),1,16,12,3); testar("SLTI",SLTI(1,2,15),1,1,12,3); testar("SLTIU",SLTIU(1,2,15),1,1,12,3);
    testar("XORI",XORI(1,2,3),1,15,12,3); testar("ORI",ORI(1,2,3),1,15,12,3); testar("ANDI",ANDI(1,2,3),1,0,12,3);
    testar("SLLI",SLLI(1,2,2),1,48,12,3); testar("SRLI",SRLI(1,2,2),1,3,12,3); testar("SRAI",SRAI(1,2,2),1,3,12,3);
    testar("MAX 12,3",MAX(1,2,3),1,12,12,3);

    printf("\n=== VALORES NEGATIVOS (com sinal x sem sinal) ===\n");
    testar("SLT -1 < 1 (com sinal)",SLT(1,2,3),1,1,0xFFFFFFFFu,1);
    testar("SLTU 0xFFFFFFFF < 1 (sem sinal)",SLTU(1,2,3),1,0,0xFFFFFFFFu,1);
    testar("SLTI -5 < -2",SLTI(1,2,-2),1,1,(uint32_t)-5,0);
    testar("SLTIU 12 < 0xFFFFFFFF",SLTIU(1,2,-1),1,1,12,0);
    testar("ADDI imediato negativo",ADDI(1,2,-20),1,(uint32_t)-8,12,0);
    testar("SRAI preserva o sinal",SRAI(1,2,2),1,(uint32_t)-4,(uint32_t)-16,0);
    testar("SRLI preenche com zeros",SRLI(1,2,2),1,0x3FFFFFFCu,(uint32_t)-16,0);
    testar("SRA por 31",SRA(1,2,3),1,0xFFFFFFFFu,0x80000000u,31);
    testar("MAX -4,7",MAX(1,2,3),1,7,(uint32_t)-4,7);
    testar("MAX -4,-9",MAX(1,2,3),1,(uint32_t)-4,(uint32_t)-4,(uint32_t)-9);
    testar("MAX INT_MAX,INT_MIN (com sinal)",MAX(1,2,3),1,0x7FFFFFFFu,0x7FFFFFFFu,0x80000000u);
    testar("MAX valores iguais",MAX(1,2,3),1,5,5,5);
    testar("MAX com rd = rs1",MAX(2,2,3),2,9,(uint32_t)-1,9);
    testar("x0 nao pode ser alterado",ADDI(0,2,5),0,0,12,3);

    printf("\n=== DESVIOS E SALTOS ===\n");
    testar_pc("BEQ tomado",BEQ(2,3,8),5,5,8); testar_pc("BNE nao tomado",BNE(2,3,8),5,5,4);
    testar_pc("BLT tomado",BLT(2,3,8),3,5,8); testar_pc("BGE tomado",BGE(2,3,8),5,3,8);
    testar_pc("BLTU tomado",BLTU(2,3,8),3,5,8); testar_pc("BGEU tomado",BGEU(2,3,8),5,3,8);
    testar_pc("BLT -1 < 1 tomado (com sinal)",BLT(2,3,8),(uint32_t)-1,1,8);
    testar_pc("BLTU 0xFFFFFFFF < 1 nao tomado",BLTU(2,3,8),(uint32_t)-1,1,4);
    testar_pc("BGE -1 >= 1 nao tomado",BGE(2,3,8),(uint32_t)-1,1,4);
    testar_pc("BGEU 0xFFFFFFFF >= 1 tomado",BGEU(2,3,8),(uint32_t)-1,1,8);
    testar_pc("JAL +12",JAL(1,12),0,0,12);
    checar("JAL grava PC+4 em rd",cpu_ler_reg(&c,1)==4);
    testar_pc("JALR para x2+4 (bit 0 zerado)",JALR(1,2,4),0x101,0,0x104);
    checar("JALR grava PC+4 em rd",cpu_ler_reg(&c,1)==4);
    testar("LUI 0x80 -> 0x80000",LUI(1,0x80),1,0x80000u,0,0);
    testar("AUIPC 1 em PC=0 -> 0x1000",AUIPC(1,1),1,0x1000u,0,0);
    {   /* desvio para tras: laco que conta ate 10 */
        uint32_t p[]={ADDI(5,0,0),ADDI(6,0,10),ADDI(5,5,1),BLT(5,6,-4),EBREAK()};
        computador_reset(&c); programa_carregar_palavras(p,5,0); cpu_executar(&c,1000,false);
        checar("LACO com desvio para tras (x5 = 10)",cpu_ler_reg(&c,5)==10 && c.halted);
    }
}

static void testes_memoria_barramento(void){
    uint32_t v=0;
    printf("\n=== MAPA DE MEMORIA E BARRAMENTO ===\n");
    computador_reset(&c);
    checar("RAM inicio 0x00000 (escrita/leitura)",barramento_escrever(0x00000,0x11) && barramento_ler(0x00000,&v) && v==0x11);
    checar("RAM fim 0x7FFFC",barramento_escrever(0x7FFFC,0x22) && barramento_ler(0x7FFFC,&v) && v==0x22);
    checar("VRAM inicio 0x80000",barramento_escrever(0x80000,'A') && barramento_ler(0x80000,&v) && v=='A');
    checar("VRAM fim 0x8FFFC",barramento_escrever(0x8FFFC,0x33) && barramento_ler(0x8FFFC,&v) && v==0x33);
    checar("Area reservada 0x90000 gera erro",!barramento_escrever(0x90000,1) && !barramento_ler(0x9FBFC,&v));
    checar("Fora do mapa 0xA0000 gera erro",!barramento_ler(0xA0000,&v));
    checar("Endereco desalinhado gera erro",!barramento_ler(0x2002,&v));
    barramento_escrever(0x2000,0xABCD);
    checar("Linhas do barramento: endereco/dados/controle",barramento.endereco==0x2000 && barramento.dados==0xABCD && barramento.controle==CTRL_ESCRITA);
    checar("Regioes do mapa",!strcmp(barramento_regiao(0x100),"RAM") && !strcmp(barramento_regiao(0x80010),"VRAM") &&
           !strcmp(barramento_regiao(0x90000),"RESERVADO") && !strcmp(barramento_regiao(0x9FC00),"E/S"));
    perifericos_tecla('x');
    checar("E/S: TECLADO_STATUS = 1 apos tecla",barramento_ler(ES_TECLADO_STATUS,&v) && v==1);
    checar("E/S: TECLADO_DADO = 'x'",barramento_ler(ES_TECLADO_DADO,&v) && v=='x');
    checar("E/S: leitura do dado limpa o status",barramento_ler(ES_TECLADO_STATUS,&v) && v==0);
    checar("E/S: tecla comum nao pede interrupcao",!barramento.irq);
    perifericos_tecla('i');
    checar("E/S: tecla 'i' pede interrupcao no barramento",barramento.irq && barramento.irq_origem==IRQ_TECLADO);
    {   /* SW/LW com deslocamento positivo e negativo */
        uint32_t p[]={LUI(2,0x2),ADDI(3,0,77),SW(3,-4,2),LW(4,-4,2),SW(3,100,2),LW(5,100,2),EBREAK()};
        computador_reset(&c); programa_carregar_palavras(p,7,0); cpu_executar(&c,100,false);
        checar("SW/LW com offset negativo (0x1FFC)",palavra(0x1FFC)==77 && cpu_ler_reg(&c,4)==77);
        checar("SW/LW com offset positivo (0x2064)",palavra(0x2064)==77 && cpu_ler_reg(&c,5)==77);
    }
    {   /* programa grava na VRAM com SW e le teclado mapeado com LW */
        uint32_t p[]={LUI(1,0x80),ADDI(2,0,'O'),SW(2,0,1),ADDI(2,0,'K'),SW(2,4,1),EBREAK()};
        computador_reset(&c); programa_carregar_palavras(p,6,0); cpu_executar(&c,100,false);
        checar("SW na VRAM (E/S programada)",palavra(0x80000)=='O' && palavra(0x80004)=='K');
    }
    {   /* acesso a area reservada para a CPU */
        uint32_t p[]={LUI(1,0x90),LW(2,0,1),EBREAK()};
        computador_reset(&c); programa_carregar_palavras(p,3,0); cpu_executar(&c,100,false);
        checar("LW na area reservada para a CPU com erro",c.halted && !strcmp(c.motivo_parada,"erro de execucao"));
    }
    {   /* busca: a instrucao vem da RAM pelo barramento */
        uint32_t p[]={ADDI(1,0,1),EBREAK()};
        computador_reset(&c); computador_usar_cache=false; cache_reset(false);
        programa_carregar_palavras(p,2,0); cpu_step(&c,false);
        checar("FETCH le a instrucao pelo barramento",barramento.leituras==1 && barramento.endereco==0);
        computador_usar_cache=true;
    }
}

static void testes_interrupcao(void){
    printf("\n=== INTERRUPCAO ===\n");
    uint32_t p[]={ADDI(5,0,1),ADDI(5,5,1),ADDI(5,5,1),EBREAK()};
    uint32_t isr[]={ADDI(6,6,1),MRET()};
    computador_reset(&c); programa_carregar_palavras(p,4,0); programa_carregar_palavras(isr,2,ENDERECO_INTERRUPCAO);
    cpu_solicitar_interrupcao(&c);
    cpu_step(&c,false);
    checar("Desvia para a rotina em 0x1000 apos a instrucao",c.pc==ENDERECO_INTERRUPCAO && c.mepc==4 && !c.mie);
    cpu_solicitar_interrupcao(&c);
    cpu_step(&c,false);
    checar("Nao aninha: nova interrupcao espera o MRET",c.pc==ENDERECO_INTERRUPCAO+4 && c.interrupcoes_atendidas==1);
    cpu_step(&c,false);
    checar("Pedido pendente e atendido logo apos o MRET",c.pc==ENDERECO_INTERRUPCAO && c.interrupcoes_atendidas==2);
    cpu_executar(&c,100,false);
    checar("Retorna ao programa e termina (x5=3, x6=2)",cpu_ler_reg(&c,5)==3 && cpu_ler_reg(&c,6)==2 && c.halted && c.mie);
    {
        computador_reset(&c); programa_carregar_palavras(p,4,0); programa_garantir_isr();
        perifericos_tecla('i');
        cpu_executar(&c,100,false);
        checar("Tecla 'i': rotina padrao conta a interrupcao",palavra(END_CONT_INT)==1 && c.mcause==IRQ_TECLADO && cpu_ler_reg(&c,5)==3);
        checar("Rotina preserva sp (pilha)",cpu_ler_reg(&c,2)==TOPO_PILHA);
    }
    {   /* rotina padrao funciona mesmo com x2 (sp) usado como registrador comum */
        uint32_t q[]={ADDI(2,0,5),ADDI(5,0,1),ADDI(5,5,1),EBREAK()};
        computador_reset(&c); programa_carregar_palavras(q,4,0); programa_garantir_isr();
        cpu_solicitar_interrupcao(&c);
        cpu_executar(&c,100,false);
        checar("Rotina padrao nao depende de sp (x2=5)",c.halted && !strcmp(c.motivo_parada,"EBREAK (fim do programa)") && palavra(END_CONT_INT)==1 && cpu_ler_reg(&c,2)==5);
    }
}

static void testes_cache(void){
    uint32_t v;
    printf("\n=== CACHE (256 linhas, 4 vias, LRU) E MMU ===\n");
    computador_usar_cache=true; computador_reset(&c);
    checar("Cache tem 256 linhas (64 conjuntos x 4 vias)",CACHE_CONJUNTOS*CACHE_VIAS==256);
    ram_escrever(0x2000,10); ram_escrever(0x2004,20);
    mmu_ler(0x2000,&v);
    checar("Primeira leitura: falta",cache.faltas==1 && cache.acertos==0 && v==10);
    mmu_ler(0x2004,&v);
    checar("Mesmo bloco: acerto",cache.acertos==1 && v==20);
    mmu_escrever(0x2000,99);
    checar("Write-through: RAM e cache atualizadas",palavra(0x2000)==99 && mmu_ler(0x2000,&v) && v==99 && cache.acertos==2);
    cache_reset(true);
    for(uint32_t k=0;k<4;k++) mmu_ler(k*1024u,&v);           /* 4 blocos no mesmo conjunto */
    mmu_ler(0,&v);                                         /* bloco 0 fica recente */
    mmu_ler(4u*1024u,&v);                                  /* 5o bloco: expulsa o LRU (bloco 1) */
    checar("LRU: 5o bloco no conjunto causa substituicao",cache.substituicoes==1);
    checar("LRU: bloco recente (0) continua na cache",cache_procurar(0)!=NULL);
    checar("LRU: bloco menos usado (1024) foi expulso",cache_procurar(1024)==NULL);
    uint64_t f=cache.faltas, a=cache.acertos;
    mmu_ler(0x80000,&v);
    checar("VRAM nao e cacheada",cache.faltas==f && cache.acertos==a);
}

static void testes_pipeline(void){
    printf("\n=== PIPELINE (modelo de 5 estagios) ===\n");
    uint32_t p[]={LW(1,0x400,0),ADD(2,1,1),BEQ(0,0,8),ADDI(3,0,1),EBREAK()};
    computador_reset(&c); programa_carregar_palavras(p,5,0); cpu_executar(&c,100,false);
    checar("Hazard load-use gera 1 bolha",pipeline.bolhas_load_use==1);
    checar("Desvio tomado descarta 2 ciclos",pipeline.descartes_desvio==2);
    checar("Ciclos = instrucoes + 4 + bolhas + descartes",pipeline_ciclos()==pipeline.instrucoes+4+1+2);
}

static void testes_programas(void){
    printf("\n=== PROGRAMA DE TESTE COMPLETO ===\n");
    ConfigES salvo=config_es;
    computador_reset(&c); programa_carregar_teste();
    cpu_executar(&c,1500,false); perifericos_tecla('i');
    cpu_executar(&c,1000,false); perifericos_tecla('q');
    cpu_executar(&c,100000,false);
    checar("Programa termina com EBREAK",c.halted && !strcmp(c.motivo_parada,"EBREAK (fim do programa)"));
    checar("MAX encontrou o maior valor (42)",palavra(END_RESULT_MAX)==42);
    checar("Soma do vetor (87)",palavra(END_RESULT_SOMA)==87);
    checar("Interrupcao do teclado atendida 1 vez",palavra(END_CONT_INT)==1 && c.interrupcoes_atendidas==1);
    {
        const char *esperado="MAIOR VALOR (MAX) = 42"; int ok=1;
        for(int k=0;esperado[k];k++) if(palavra(VRAM_INICIO+(uint32_t)(2*VIDEO_COLUNAS+k)*4u)!=(uint32_t)(unsigned char)esperado[k]) ok=0;
        checar("VRAM linha 2 = \"MAIOR VALOR (MAX) = 42\"",ok);
        checar("VRAM: rotina de interrupcao atualizou o contador",palavra(VRAM_INICIO+(uint32_t)(5*VIDEO_COLUNAS+24)*4u)=='1');
    }
    checar("Cache teve acertos no programa",cache.acertos>cache.faltas);

    printf("\n=== ARQUIVO .HEX (exportar e carregar) ===\n");
    computador_reset(&c); programa_carregar_teste();
    config_es.intervalo_vram=0;
    {
        int exportou=programa_exportar_hex("simulador_teste_tmp.hex","teste automatico");
        computador_reset(&c);
        int carregou=exportou && programa_carregar_hex("simulador_teste_tmp.hex");
        remove("simulador_teste_tmp.hex");
        perifericos_tecla('q');
        cpu_executar(&c,100000,false);
        checar("Programa recarregado do .hex produz o mesmo resultado",carregou && palavra(END_RESULT_MAX)==42 && palavra(END_RESULT_SOMA)==87);
    }
    {
        const char *casos[]={"@\n01\n","@0000000G\n01\n","@100000000\n01\n","@00000000\n100000000\n"};
        bool rejeitou=true;
        for(size_t k=0;k<sizeof casos/sizeof casos[0];k++){
            FILE *arquivo=fopen("simulador_teste_tmp.hex","wb");
            if(!arquivo){ rejeitou=false; break; }
            fputs(casos[k],arquivo);
            if(fclose(arquivo)!=0 || programa_carregar_hex("simulador_teste_tmp.hex")) rejeitou=false;
        }
        remove("simulador_teste_tmp.hex");
        checar("Carregador rejeita marcadores invalidos e numeros acima de 32 bits",rejeitou);
    }

    printf("\n=== BENCHMARK (bubble sort) ===\n");
    computador_reset(&c); programa_carregar_benchmark(64);
    cpu_executar(&c,5000000,false);
    checar("Bubble sort de 64 inteiros termina ordenado",c.halted && palavra(END_DADOS)==1);
    config_es=salvo;
}

int executar_testes(void){
    ConfigES salvo=config_es; bool cache_salva=computador_usar_cache;
    config_es.intervalo_vram=0; config_es.teclado_ativo=false; config_es.mostrar_eventos=false;
    computador_usar_cache=true;
    ok_total=0; total=0;
    printf("\n=== TESTES AUTOMATICOS DO SIMULADOR ===\n");
    testes_decodificacao();
    testes_execucao();
    testes_memoria_barramento();
    testes_interrupcao();
    testes_cache();
    testes_pipeline();
    testes_programas();
    printf("\nResultado: %d/%d verificacoes passaram.\n",ok_total,total);
    config_es=salvo; computador_usar_cache=cache_salva;
    return total-ok_total;
}
