#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <inttypes.h>
#include "depurador.h"
#include "decodificador.h"
#include "barramento.h"
#include "ram.h"
#include "mmu.h"
#include "cache.h"
#include "perifericos.h"
#include "pipeline.h"
#include "computador.h"
#include "programa.h"

#define MAX_BREAKPOINTS 16
#define LIMITE_CONTINUAR 50000000u

static uint32_t breakpoints[MAX_BREAKPOINTS];
static int n_breakpoints;

static bool eh_breakpoint(uint32_t e){ for(int k=0;k<n_breakpoints;k++) if(breakpoints[k]==e) return true; return false; }
static uint32_t numero(const char *s){ return (uint32_t)strtoll(s,NULL,0); }

static int indice_registrador(const char *s){
    if((s[0]=='x' || s[0]=='X') && s[1]>='0' && s[1]<='9'){ int n=atoi(s+1); return (n>=0 && n<32)?n:-1; }
    if(s[0]>='0' && s[0]<='9'){ int n=atoi(s); return (n>=0 && n<32)?n:-1; }
    if(strcmp(s,"fp")==0) return 8;
    for(int k=0;k<32;k++) if(strcmp(s,cpu_nome_reg((uint8_t)k))==0) return k;
    return -1;
}

static void mostrar_instrucao(const CPU *c,uint32_t e){
    uint32_t w=0; Instrucao i; char txt[64]="(nao e instrucao valida)";
    if(!ram_ler(e,&w)){ printf("   0x%08X: (fora da RAM)\n",e); return; }
    if(decodificar(w,&i)){ i.pc=e; desmontar(&i,txt,sizeof txt); }
    printf("%s 0x%08X: %08X  %s%s\n",e==c->pc?"=>":"  ",e,w,txt,eh_breakpoint(e)?"   [breakpoint]":"");
}

static void mostrar_memoria(uint32_t e,long q){
    for(long k=0;k<q;k++,e+=4u){
        uint32_t v=0;
        if(e>=ES_INICIO && e<=ES_FIM){ printf("  0x%08X: (E/S mapeada - leia com LW no programa)\n",e); continue; }
        if(!ram_ler(e,&v)){ printf("  0x%08X: (%s - acesso invalido)\n",e,barramento_regiao(e)); continue; }
        printf("  0x%08X [%s]: 0x%08X  %11d  '%c'\n",e,barramento_regiao(e),v,(int32_t)v,(v>=32u && v<127u)?(int)v:'.');
    }
}

static void ajuda(void){
    printf("Comandos:\n"
           "  s [n]           executa n instrucoes mostrando cada uma (padrao 1)\n"
           "  c               continua ate EBREAK, breakpoint ou ESC\n"
           "  b <end>         liga/desliga breakpoint no endereco\n"
           "  r               mostra registradores e PC\n"
           "  x <reg> <valor> altera registrador (ex.: x a0 10 | x x5 0xFF)\n"
           "  pc <end>        altera o PC\n"
           "  m <end> [n]     mostra n palavras da memoria (RAM/VRAM)\n"
           "  w <end> <valor> escreve uma palavra na memoria\n"
           "  i <end> <hex>   substitui a instrucao carregada no endereco\n"
           "  d [end] [n]     desmonta n instrucoes\n"
           "  v               mostra a VRAM agora\n"
           "  k <tecla>       envia tecla ao teclado mapeado ('i' gera interrupcao)\n"
           "  irq             pede interrupcao de software\n"
           "  n <N>           define o N da E/S programada (VRAM a cada N instrucoes)\n"
           "  cache | p | est estatisticas da cache | pipeline | barramento e geral\n"
           "  t               recarrega o programa de teste\n"
           "  l <arquivo>     carrega um arquivo .hex\n"
           "  q               sai do modo interativo\n");
}

void depurador_executar(CPU *c){
    char linha[256];
    printf("\n=== MODO INTERATIVO (depurador) ===  Digite 'h' para ajuda.\n");
    for(;;){
        char cmd[16]="", a1[128]="", a2[128]="";
        int n;
        if(c->halted) printf("[CPU parada: %s]\n",c->motivo_parada);
        mostrar_instrucao(c,c->pc);
        printf("> "); fflush(stdout);
        if(!fgets(linha,sizeof linha,stdin)) break;
        n=sscanf(linha,"%15s %127s %127s",cmd,a1,a2);
        if(n<=0) continue;

        if(!strcmp(cmd,"h") || !strcmp(cmd,"ajuda")) ajuda();
        else if(!strcmp(cmd,"s")){
            long k=(n>1)?strtol(a1,NULL,0):1;
            if(k<1) k=1;
            for(long j=0;j<k && !c->halted;j++){
                if(!cpu_step(c,true)) break;
                if(j+1<k && eh_breakpoint(c->pc)){ printf("Breakpoint em 0x%08X\n",c->pc); break; }
            }
        }
        else if(!strcmp(cmd,"c")){
            uint64_t k=0;
            while(!c->halted){
                if(!cpu_step(c,false)) break;
                k++;
                if(eh_breakpoint(c->pc)){ printf("Breakpoint em 0x%08X\n",c->pc); break; }
                if(perifericos_pausa_solicitada()){ printf("Pausado (ESC).\n"); break; }
                if(k>=LIMITE_CONTINUAR){ printf("Limite de instrucoes atingido.\n"); break; }
            }
            printf("%" PRIu64 " instrucoes executadas.\n",k);
        }
        else if(!strcmp(cmd,"b")){
            uint32_t e;
            if(n<2){ printf("Breakpoints:"); for(int k=0;k<n_breakpoints;k++) printf(" 0x%08X",breakpoints[k]); printf("\n"); continue; }
            e=numero(a1)&~3u;
            if(eh_breakpoint(e)){
                for(int k=0;k<n_breakpoints;k++) if(breakpoints[k]==e){ breakpoints[k]=breakpoints[--n_breakpoints]; break; }
                printf("Breakpoint removido de 0x%08X\n",e);
            } else if(n_breakpoints<MAX_BREAKPOINTS){ breakpoints[n_breakpoints++]=e; printf("Breakpoint em 0x%08X\n",e); }
        }
        else if(!strcmp(cmd,"r")) cpu_mostrar_estado(c);
        else if(!strcmp(cmd,"x")){
            int r=indice_registrador(a1);
            if(n<3 || r<0) printf("Uso: x <registrador> <valor>\n");
            else { cpu_escrever_reg(c,(uint8_t)r,numero(a2)); printf("%s = 0x%08X\n",cpu_nome_reg((uint8_t)r),cpu_ler_reg(c,(uint8_t)r)); }
        }
        else if(!strcmp(cmd,"pc")){ if(n<2) printf("Uso: pc <endereco>\n"); else { c->pc=numero(a1); c->halted=false; } }
        else if(!strcmp(cmd,"m")) mostrar_memoria(((n>1)?numero(a1):c->pc)&~3u,(n>2)?strtol(a2,NULL,0):8);
        else if(!strcmp(cmd,"w")){
            if(n<3) printf("Uso: w <endereco> <valor>\n");
            else if(mmu_escrever(numero(a1),numero(a2))) printf("MEM[0x%08X] = 0x%08X\n",numero(a1),numero(a2));
            else printf("Endereco invalido (%s).\n",barramento_regiao(numero(a1)));
        }
        else if(!strcmp(cmd,"i")){
            if(n<3){ printf("Uso: i <endereco> <instrucao em hex>\n"); continue; }
            uint32_t e=numero(a1)&~3u, w=(uint32_t)strtoul(a2,NULL,16); Instrucao t;
            if(!decodificar(w,&t)) printf("Aviso: 0x%08X nao e uma instrucao valida.\n",w);
            if(e<=RAM_FIM && mmu_escrever(e,w)){ printf("Instrucao alterada:\n"); mostrar_instrucao(c,e); }
            else printf("Endereco invalido para instrucao.\n");
        }
        else if(!strcmp(cmd,"d")){
            uint32_t e=((n>1)?numero(a1):c->pc)&~3u; long q=(n>2)?strtol(a2,NULL,0):10;
            for(long j=0;j<q;j++) mostrar_instrucao(c,e+(uint32_t)j*4u);
        }
        else if(!strcmp(cmd,"v")) video_mostrar(c->instrucoes_executadas,true);
        else if(!strcmp(cmd,"k")){
            if(n<2) printf("Uso: k <tecla>\n");
            else { perifericos_tecla((unsigned char)a1[0]); printf("Tecla '%c' enviada ao teclado%s.\n",a1[0],(a1[0]=='i' || a1[0]=='I')?" (pedido de interrupcao no barramento)":""); }
        }
        else if(!strcmp(cmd,"irq")){ cpu_solicitar_interrupcao(c); printf("Pedido de interrupcao colocado no barramento.\n"); }
        else if(!strcmp(cmd,"n")){ if(n>1) config_es.intervalo_vram=numero(a1); printf("VRAM enviada ao terminal a cada %u instrucoes (0 = desligado).\n",config_es.intervalo_vram); }
        else if(!strcmp(cmd,"cache")) cache_mostrar_estatisticas();
        else if(!strcmp(cmd,"p")){ pipeline_mostrar_estagios(); pipeline_relatorio(); }
        else if(!strcmp(cmd,"est")) computador_estatisticas(c);
        else if(!strcmp(cmd,"t")){ computador_reset(c); programa_carregar_teste(); printf("Programa de teste carregado.\n"); }
        else if(!strcmp(cmd,"l")){
            if(n<2) printf("Uso: l <arquivo.hex>\n");
            else { computador_reset(c); if(programa_carregar_hex(a1)) programa_garantir_isr(); }
        }
        else if(!strcmp(cmd,"q") || !strcmp(cmd,"sair")) break;
        else printf("Comando desconhecido. Digite 'h' para ajuda.\n");
    }
}
