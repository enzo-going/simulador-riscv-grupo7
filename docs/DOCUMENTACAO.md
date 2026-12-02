# Documentação técnica — Simulador RISC-V RV32I (Grupo 7 · MAX)

Este documento explica como cada bloco do enunciado foi implementado, como uma instrução percorre o simulador e como usar cada recurso. Visão geral, compilação e execução estão no [README](../README.md).

## Sumário

1. [Visão geral e decisões de projeto](#1-visão-geral-e-decisões-de-projeto)
2. [CPU](#2-cpu)
3. [Barramento](#3-barramento)
4. [Memória RAM/VRAM](#4-memória-ramvram)
5. [Periféricos e E/S programada](#5-periféricos-e-es-programada)
6. [Interrupções](#6-interrupções)
7. [Programa de teste](#7-programa-de-teste)
8. [Bônus: cache e MMU](#8-bônus-cache-e-mmu)
9. [Bônus: modo interativo](#9-bônus-modo-interativo-depurador)
10. [Bônus: performance](#10-bônus-performance)
11. [Bônus: pipeline](#11-bônus-pipeline-modelo-de-temporização)
12. [Formato dos arquivos .hex](#12-formato-dos-arquivos-hex)
13. [Testes automáticos](#13-testes-automáticos)
14. [Limitações conhecidas](#14-limitações-conhecidas)

---

## 1. Visão geral e decisões de projeto

- **Linguagem:** C11, sem bibliotecas externas. Compila com GCC (Windows/MinGW-w64 e Linux) sem avisos com `-Wall -Wextra -Werror`.
- **Organização:** um módulo por bloco do diagrama do enunciado (CPU, barramento, memória, E/S), mantendo a estrutura da etapa anterior do grupo (`cpu.c`, `decodificador.c`, `ula.c`, `registradores.c`, `instrucoes/`).
- **Simulador funcional de ciclo único:** cada chamada de `cpu_step` executa uma instrução completa (busca → decodificação → execução → memória → escrita → PC), como o processador da figura 5.
- **Tudo passa pelo barramento:** a CPU não acessa a memória diretamente. Busca, `LW` e `SW` vão CPU → MMU/cache → barramento → RAM/VRAM/periféricos.

```
            +-----------+      +------------+      +---------------------------+
  CPU  <--> | MMU/cache | <--> | BARRAMENTO | <--> | RAM 0x00000-0x7FFFF       |
 (cpu.c)    | (mmu.c,   |      | dados 32b  |      | VRAM 0x80000-0x8FFFF      |
            |  cache.c) |      | end.  32b  |      | (reservado: erro)         |
            +-----------+      | controle   | <--> | E/S 0x9FC00-0x9FFFF       |
                               +------------+      |  teclado, video           |
                                    ^  IRQ         +---------------------------+
                                    +------------- teclado (tecla 'i')
```

## 2. CPU

### 2.1 Estado (`cpu.h`)

| Campo | Função |
|---|---|
| `registradores[32]` | banco x0–x31 (x0 sempre lê 0 e ignora escrita — `registradores.c`) |
| `pc` | contador de programa; começa em `0x00000` |
| `mtvec`, `mepc`, `mcause`, `mie` | subconjunto mínimo dos registradores de máquina para interrupções |
| `instrucoes_executadas`, `interrupcoes_atendidas`, `halted`, `motivo_parada` | estado da execução |

No reset, `sp` (x2) recebe `0x7FFF0` (topo da RAM) e as interrupções ficam habilitadas.

### 2.2 Ciclo de uma instrução (`cpu_step`)

1. **Fetch:** `cpu_buscar_instrucao` confere alinhamento e se o PC está na RAM e lê a palavra por `mmu_ler` → barramento.
2. **Decode:** `decodificar` extrai `opcode` (bits 6–0), `rd` (11–7), `funct3` (14–12), `rs1` (19–15), `rs2` (24–20) e `funct7` (31–25); monta o imediato do formato com extensão de sinal; gera os sinais de controle.
3. **PC + 4** é calculado (somador do caminho de dados).
4. **Execute / Memory / Write back:** a CPU encaminha a instrução para o módulo da categoria:
   - `instrucoes/aritmeticas.c` — ADD, SUB, ADDI, SLT, SLTU, SLTI, SLTIU, **MAX**, LUI, AUIPC
   - `instrucoes/logicas.c` — SLL, SRL, SRA, XOR, OR, AND e versões com imediato
   - `instrucoes/memoria.c` — LW, SW (endereço = rs1 + imediato, calculado como na ULA)
   - `instrucoes/desvios.c` — BEQ, BNE, BLT, BGE, BLTU, BGEU, JAL, JALR
   - ECALL/EBREAK encerram o programa; FENCE não tem efeito; `MRET` retorna da interrupção.
5. **Periféricos:** `perifericos_apos_instrucao` consulta o teclado e, a cada N instruções, a E/S programada.
6. **Ciclo de interrupção:** se houver pedido no barramento e `mie = 1`, a CPU desvia para a rotina (seção 6).

### 2.3 Decodificação e imediatos

| Formato | Opcode | Imediato (montado em `decodificador.c`) |
|---|---|---|
| R | `0110011` (0x33), `0001011` (0x0B, MAX) | — |
| I | `0010011` (0x13), `0000011` (LW), `1100111` (JALR) | `inst[31:20]`, 12 bits com sinal |
| S | `0100011` (0x23) | `inst[31:25] ‖ inst[11:7]` |
| B | `1100011` (0x63) | `inst[31] ‖ inst[7] ‖ inst[30:25] ‖ inst[11:8] ‖ 0` (13 bits) |
| U | `0110111` (LUI), `0010111` (AUIPC) | `inst[31:12] << 12` |
| J | `1101111` (JAL) | `inst[31] ‖ inst[19:12] ‖ inst[20] ‖ inst[30:21] ‖ 0` (21 bits) |

A extensão de sinal usa `sinal(valor, bits) = (valor XOR m) − m`, com `m = 1 << (bits−1)`.
`funct3`/`funct7` escolhem a operação exata (ex.: `funct7 = 0000000` → ADD, `0100000` → SUB). Combinações não definidas (como `funct7 = 0000001`, a MUL da extensão M) são rejeitadas como **instrução inválida** e a CPU para.

### 2.4 Unidade de controle (figura 5)

Gerada em `gerar_controle` a partir do formato:

| Instrução | RegWrite | ALUSrc | MemRead | MemWrite | MemtoReg | Branch | Jump |
|---|:-:|:-:|:-:|:-:|:-:|:-:|:-:|
| Tipo R (inclui MAX) | 1 | 0 | 0 | 0 | 0 | 0 | 0 |
| Tipo I (ADDI…) | 1 | 1 | 0 | 0 | 0 | 0 | 0 |
| LW | 1 | 1 | 1 | 0 | 1 | 0 | 0 |
| SW | 0 | 1 | 0 | 1 | 0 | 0 | 0 |
| Tipo B | 0 | 0 | 0 | 0 | 0 | 1 | 0 |
| LUI/AUIPC | 1 | 1 | 0 | 0 | 0 | 0 | 0 |
| JAL/JALR | 1 | — | 0 | 0 | 0 | 0 | 1 |

Os sinais são usados de fato: **ALUSrc** é o MUX do segundo operando da ULA (`aritmeticas.c`, `logicas.c`), **MemRead/MemWrite** escolhem leitura ou escrita em `memoria.c`, e **MemRead/RegWrite** alimentam a detecção de hazards do modelo de pipeline.

### 2.5 ULA (`ula.c`)

Recebe a operação e dois operandos de 32 bits. Deslocamentos usam `b & 31`; SRA replica o bit 31; SLT/SLTI comparam com sinal (`int32_t`), SLTU/SLTIU sem sinal. **MAX** devolve `(int32_t)a >= (int32_t)b ? a : b`.

### 2.6 Instrução MAX (Grupo 7)

- Customizada, conforme o enunciado → opcode **custom-0 `0x0B`**, formato R, `funct3 = 000`, `funct7 = 0000000`.
- `MAX rd, rs1, rs2`: `rd = max(rs1, rs2)` com sinal; `rs1` e `rs2` não mudam; `rd = x0` é ignorado como em qualquer instrução.
- Testes cobrem positivos, negativos, `INT_MAX × INT_MIN`, valores iguais e `rd = rs1`.
- Observação: a extensão Zbb oficial do RISC-V também tem uma `max` (opcode `0x33`, funct7 `0000101`, funct3 `110`). Como o enunciado pede uma instrução customizada, o grupo usa o espaço custom-0. Trocar a codificação exigiria mudar só `decodificador.c` (caso `0x0B`) e `montador.h` (macro `MAX`).

### 2.7 Instruções além das 27 obrigatórias

LUI, AUIPC, JAL, JALR, FENCE, ECALL e EBREAK completam a base RV32I da figura 2 e permitem rodar código real (por exemplo, `LUI` forma o endereço `0x80000` da VRAM e `JAL`/`JALR` fazem sub-rotinas). `MRET` é a única instrução privilegiada implementada, usada para sair da rotina de interrupção. Cargas/armazenamentos de byte e meia palavra (LB, LH, SB, SH...) não fazem parte do escopo.

## 3. Barramento

`barramento.c` modela as três partes pedidas:

| Parte | Campo | Largura | Papel |
|---|---|---|---|
| Barramento de endereços | `barramento.endereco` | 32 bits | posição a ler/escrever |
| Barramento de dados | `barramento.dados` | 32 bits | valor que trafega entre os blocos |
| Barramento de controle | `barramento.controle`, `barramento.irq`, `irq_origem` | — | permissão de **leitura** (`CTRL_LEITURA`) ou **escrita** (`CTRL_ESCRITA`) e linha de **pedido de interrupção** |

Uma transação: o mestre coloca o endereço (e o dado, se for escrita) e o sinal de controle; o **decodificador de endereços** (`despachar`) ativa o bloco correspondente:

- `0x00000–0x8FFFF` → `ram.c` (RAM principal e VRAM)
- `0x9FC00–0x9FFFF` → `perifericos.c`
- reservado, fora do mapa ou desalinhado → **erro de barramento** (contado em `barramento.erros`; a CPU para com "erro de execução")

Na leitura, o bloco coloca o valor no barramento de dados; na escrita, grava o valor que está nele. O barramento também conta leituras e escritas (mostrado nas estatísticas e no benchmark).

## 4. Memória RAM/VRAM

`ram.c` guarda uma **matriz de palavras de 32 bits** (32 colunas de bits por linha) cobrindo `0x00000–0x8FFFF` (576 KiB). O endereçamento é em bytes; o índice da linha é `endereço / 4`, e acessos precisam estar alinhados a 4 bytes.

Uso da RAM principal pelos programas do projeto:

| Endereço | Conteúdo |
|---|---|
| `0x00000` | início do programa (PC após o reset) |
| `0x007F0–0x007F7` | área onde a rotina de interrupção padrão salva t0/t1 |
| `0x01000` | rotina de interrupção (trecho pré-definido, `mtvec`) |
| `0x02000` | dados do programa de teste (vetor, maior `0x2020`, soma `0x2024`, contador de interrupções `0x2028`) |
| `0x03000` | textos (1 caractere por palavra) |
| `0x04000` | vetor do benchmark |
| `0x7FFF0` | topo da pilha (`sp` inicial) |

## 5. Periféricos e E/S programada

### 5.1 Registradores mapeados (`perifericos.h`)

| Endereço | Nome | Acesso | Descrição |
|---|---|---|---|
| `0x9FC00` | TECLADO_STATUS | leitura | 1 se há tecla disponível |
| `0x9FC04` | TECLADO_DADO | leitura | código ASCII da tecla; a leitura zera o status |
| `0x9FC08` | VIDEO_CONTROLE | escrita | pede a exibição imediata da VRAM |
| `0x9FC0C` | CONTADOR | leitura | instruções executadas (32 bits baixos) |

### 5.2 E/S programada (VRAM → terminal)

- A VRAM é uma tela de texto de **40 colunas × 12 linhas**; cada palavra é uma célula e o **byte menos significativo é o caractere ASCII**. Assim, o programa escreve cada caractere com um único **`SW`**, como pede o enunciado (célula da linha `l`, coluna `c` = `0x80000 + (l·40 + c)·4`).
- A cada **N instruções** (padrão **N = 200**, definido pelo grupo; muda com `-n`, no menu de configurações ou com o comando `n` do depurador), o controlador de vídeo lê a VRAM **pelo barramento** e envia os caracteres ao terminal.
- Para não repetir telas iguais, a VRAM só é reenviada quando o conteúdo mudou. O programa também pode forçar a exibição escrevendo em `VIDEO_CONTROLE`.

### 5.3 Teclado

Durante a execução, o simulador consulta o teclado real a cada 256 instruções (`_kbhit`/`_getch` no Windows, `select` no Linux), só quando a entrada é um terminal. A tecla vai para `TECLADO_DADO` e `TECLADO_STATUS = 1`. A tecla **`i`** também gera interrupção, e **ESC** pausa a execução contínua. Nas demonstrações automáticas e nos testes, as teclas são simuladas com `perifericos_tecla`.

## 6. Interrupções

Implementam o "ciclo de interrupções" da figura 7 do enunciado:

1. Um dispositivo pede interrupção colocando `irq = 1` no barramento de controle (teclado com a tecla `i`, ou pedido de software com `cpu_solicitar_interrupcao`/comando `irq`).
2. **Ao fim da instrução atual**, se `mie = 1`, a CPU salva o PC de retorno em `mepc`, registra a origem em `mcause`, **desabilita** novas interrupções (`mie = 0`) e desvia para `mtvec = 0x1000`.
3. A **rotina de tratamento é código RISC-V na RAM** (trecho pré-definido em `0x1000`): salva o contexto, lê a tecla em `0x9FC04`, incrementa o contador em `0x2028`, atualiza a tela (no programa de teste) e restaura o contexto.
4. A rotina termina com **`MRET`** (`0x30200073`): `pc = mepc` e `mie = 1`, e o programa principal continua de onde parou.

Pedidos que chegam durante a rotina ficam pendentes e são atendidos logo depois do `MRET` (sem aninhamento). Se um programa carregado de `.hex` não tiver rotina em `0x1000`, o simulador instala uma rotina padrão que salva o contexto na área fixa `0x7F0`, sem depender de `sp`.

## 7. Programa de teste

Arquivos: `programas/teste_max.hex` (código de máquina com o assembly de cada palavra em comentário), `programas/teste_max.c` (versão em C de referência, que pode ser colada no Compiler Explorer) e a montagem em `CPU/programa.c` (`programa_carregar_teste`).

| Recurso do simulador | Onde o programa usa |
|---|---|
| Tipo R, Tipo I | `ADD`, `SUB`, `ADDI` (inclusive imediatos negativos) |
| LW/SW | vetor na RAM, textos, resultados, VRAM e periféricos |
| Desvios | laço do vetor (`BLT`), fim do texto (`BEQ`), espera do teclado (`BEQ`/`BNE`) |
| LUI, JAL, JALR | endereços altos (`0x80000`, `0x9FC00`) e sub-rotinas `escreve_texto` / `escreve_num` |
| **MAX** | maior valor do vetor |
| VRAM + E/S programada | título, resultados e contador na tela |
| E/S mapeada | `VIDEO_CONTROLE`, `TECLADO_STATUS`, `TECLADO_DADO` |
| Interrupção | tecla `i` → rotina em `0x1000` → `MRET` |
| Pilha | a rotina de interrupção salva t0–t2 na pilha |
| Cache | laços acertam a cache (~97,5 % de acerto) |

Resultado esperado: maior = **42**, soma = **87**, contador de interrupções = número de vezes que `i` foi pressionado. Com `main --demo`, o simulador envia `i` após 1500 instruções e `q` após 2500.

## 8. Bônus: cache e MMU

- **Organização:** 256 linhas = 64 conjuntos × 4 vias; bloco de 16 bytes (4 palavras).
- **Endereço:** `tag = bits 31–10`, `conjunto = bits 9–4`, `palavra = bits 3–2`.
- **Mapeamento:** associativo por conjunto (4 vias).
- **Substituição:** LRU (cada linha guarda o "instante" do último uso; a vítima é a via livre ou a menos usada).
- **Escrita:** write-through sem alocação (no-write-allocate). A RAM fica sempre atualizada; se o bloco estiver na cache, a cópia também é atualizada.
- **MMU (`mmu.c`):** fica entre a CPU e o barramento e decide o que é cacheável. A RAM principal é cacheada; VRAM e E/S não, porque o vídeo e os periféricos precisam ver o valor real. Na falta, o bloco inteiro é trazido em 4 leituras de barramento.
- Estatísticas: acertos, faltas, substituições e taxa de acerto (`cache`, `est` ou no fim das execuções). A cache pode ser desligada (`--sem-cache` ou menu 9) para comparar.

## 9. Bônus: modo interativo (depurador)

Menu 7, `main --depurar arquivo.hex` ou `main` → 7. Comandos:

| Comando | Ação |
|---|---|
| `s [n]` | executa n instruções mostrando cada uma |
| `c` | continua até EBREAK, breakpoint ou ESC |
| `b <end>` | liga/desliga breakpoint |
| `r` | registradores (com nomes ABI), PC e estado de interrupção |
| `x <reg> <valor>` | altera registrador (`x a0 10`, `x x5 0xFF`) |
| `pc <end>` | altera o PC |
| `m <end> [n]` | mostra memória (RAM/VRAM) |
| `w <end> <valor>` | escreve na memória |
| `i <end> <hex>` | **substitui a instrução carregada** e mostra o assembly |
| `d [end] [n]` | desmonta instruções |
| `v` | mostra a VRAM |
| `k <tecla>` | envia tecla ao teclado mapeado (`k i` gera interrupção) |
| `irq` | pedido de interrupção de software |
| `n <N>` | muda o N da E/S programada |
| `cache`, `p`, `est` | estatísticas de cache, pipeline (com os 5 estágios) e gerais |
| `t`, `l <arquivo>` | recarrega o programa de teste ou carrega um `.hex` |

Exemplo — trocar o `MAX` do laço por `ADD` e ver o resultado mudar:

```
> d 0x90 1
   0x00000090: 01D9090B  MAX s2, s2, t4
> i 0x90 01D90933
Instrucao alterada:
   0x00000090: 01D90933  ADD s2, s2, t4
> k q
> c
```

Com a troca, `0x2020` passa a guardar 94 (`v[0]` somado a todos os elementos) no lugar do maior valor (42).

## 10. Bônus: performance

- Laço principal enxuto (decodificação por `switch`, memória em vetor estático, cache em vetor fixo), compilado com `-O2`.
- `main --bench [arquivo.hex]` roda o programa **duas vezes** (com e sem cache), sem trace e sem E/S, e mostra instruções, tempo, **MIPS**, acessos ao barramento e faltas na cache.
- Sem arquivo, usa o benchmark interno (`programas/benchmark_bubble.hex`): gera 400 números (xorshift32), ordena com bubble sort e confere a ordem usando `MAX`.
- Para o benchmark do professor: converter o binário para o formato `.hex` (seção 12) e rodar `main --bench benchmark.hex`.

## 11. Bônus: pipeline (modelo de temporização)

`pipeline.c` aplica um **modelo de temporização** de pipeline clássico de 5 estágios (IF, ID, EX, MEM, WB) sobre as instruções efetivamente executadas:

- 1 instrução entra por ciclo; o enchimento custa 4 ciclos;
- **adiantamento (forwarding)** resolve dependências entre instruções de ULA;
- **hazard load-use:** 1 bolha quando a instrução usa o registrador carregado por um `LW` imediatamente anterior;
- **hazard de controle:** desvio/salto tomado descarta 2 instruções (desvio resolvido em EX, predição "não tomado").

Tempos usados (exemplo clássico de Patterson & Hennessy): ciclo único = 800 ps (IF 200 + ID 100 + EX 200 + MEM 200 + WB 100); pipeline = 200 ps (estágio mais lento). O relatório mostra ciclos, CPI, bolhas, descartes e o **speedup** (2,57× no benchmark; 1,91× no programa de teste, que tem muitos desvios). O comando `p` do depurador também mostra quais instruções ocupam cada estágio.

> Honestidade técnica: a execução continua funcional e sequencial; o pipeline é um modelo de ciclos sobre essa execução, não uma reimplementação com registradores entre estágios.

## 12. Formato dos arquivos .hex

Texto simples, compatível com `$readmemh`:

```
# comentario (tambem ';' ou '//')
@00000000          <- endereco de carga (hex)
00A00093           <- palavras de 32 bits em hex, uma ou mais por linha
00500113
@00001000          <- outro trecho (ex.: rotina de interrupcao)
...
```

`main --exportar arquivo.hex` grava o programa de teste nesse formato, com o assembly de cada instrução em comentário. Programas gerados por outras ferramentas (RARS, Compiler Explorer + objcopy) podem ser convertidos para esse formato e executados com `main arquivo.hex`.

## 13. Testes automáticos

`main --testes` (ou menu 5) executa **144 verificações** e devolve código de saída 0 quando todas passam. O GitHub Actions roda os testes, o programa de teste e o benchmark a cada push. Cobertura:

- decodificação das 27 obrigatórias + MAX + LUI/AUIPC/JAL/JALR/ECALL/EBREAK/MRET/FENCE, instruções inválidas, imediatos S/B/J (positivos, negativos e limites) e sinais de controle;
- execução de todas as operações, inclusive **valores negativos** (SLT × SLTU, BLT × BLTU, BGE × BGEU, SRA × SRL, MAX com sinal), x0 imutável, laços com desvio para trás, JAL/JALR/LUI/AUIPC;
- mapa de memória (limites de RAM/VRAM, área reservada, fora do mapa, desalinhado), linhas do barramento, periféricos e busca pelo barramento;
- interrupções (desvio, retorno, não aninhamento, pedido pendente, teclado, preservação de `sp`, rotina sem pilha);
- cache (falta/acerto, write-through, LRU, VRAM não cacheável) e pipeline (load-use, desvios, ciclos);
- programa de teste completo (resultados na RAM e na VRAM), ida e volta pelo `.hex` e benchmark.

## 14. Limitações conhecidas

- Somente acessos de palavra (LW/SW); não há LB/LH/SB/SH.
- CSRs implementados só no mínimo necessário para interrupções (sem instruções CSRRW/CSRRS); `mtvec` é fixo em `0x1000`.
- ECALL e EBREAK encerram a simulação (não há sistema operacional).
- O pipeline é um modelo de temporização (seção 11).
- No Linux, o teclado só é lido após Enter (terminal em modo linha).
