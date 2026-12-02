# Simulador de Computador RISC-V (RV32I) — Grupo 7 · instrução MAX

Projeto final de **Organização de Computadores** (Universidade Católica de Santos — Ciências da Computação).
Simulador, escrito em **C11**, de um computador completo com **CPU RV32I**, **barramento**, **memória RAM/VRAM** e **periféricos de E/S**, mais a instrução especial do **Grupo 7: `MAX`**.

**Integrantes:**

| Nome | GitHub |
|---|---|
| Enzo Liutkus Going | [@enzo-going](https://github.com/enzo-going) |
| Emanuel R. Soares | [@ErsBrasil](https://github.com/ErsBrasil) |

> Documentação técnica detalhada: [docs/DOCUMENTACAO.md](docs/DOCUMENTACAO.md)

---

## Requisitos do enunciado × implementação

| Item | Pontos | O que foi feito | Onde |
|---|---|---|---|
| 1. CPU | 3 | 27 instruções obrigatórias + **MAX** + restante da base RV32I (LUI, AUIPC, JAL, JALR, FENCE, ECALL, EBREAK). Busca da instrução **na memória principal** pelo barramento, decodificação por opcode/funct3/funct7, imediatos com extensão de sinal, unidade de controle (RegWrite, ALUSrc, MemRead, MemWrite, MemtoReg, Branch, Jump), ULA, PC+4/desvios e **interrupções** (rotina na RAM + `MRET`). | `cpu.c`, `decodificador.c`, `ula.c`, `registradores.c`, `instrucoes/` |
| 2. Barramento | 1 | 3 partes: **dados (32 bits)**, **endereços (32 bits)** e **controle** (leitura/escrita + linha de pedido de interrupção). Todo acesso da CPU (busca, LW, SW) e do vídeo passa por ele; o decodificador de endereços escolhe RAM, VRAM ou E/S. | `barramento.c` |
| 3. Memória RAM | 2 | Matriz de palavras de 32 bits com o **mapa exato do enunciado** (tabela abaixo). Área reservada e endereços fora do mapa geram erro de barramento. | `ram.c`, `barramento.h` |
| 4. E/S programada | 2 | O programa grava caracteres ASCII na **VRAM com `SW`**; a cada **N = 200 instruções** (valor definido pelo grupo, configurável) o controlador de vídeo lê a VRAM e mostra o texto no terminal. | `perifericos.c` |
| 5. Programa de teste | 2 | Programa RISC-V que usa tudo: vetor na RAM, **MAX** para achar o maior, soma, sub-rotinas (JAL/JALR), texto na VRAM, teclado mapeado e **interrupção**. | `programas/teste_max.hex`, `programas/teste_max.c`, `programa.c` |
| **Bônus** | | | |
| Cache | +2 | **256 linhas** entre CPU e barramento, associativa por conjunto (64 × 4 vias), bloco de 16 bytes, **LRU**, write-through; **MMU** decide o que é cacheável. | `cache.c`, `mmu.c` |
| Interrupção por teclado | +1 | Tecla **`i`** → controlador de teclado pede interrupção no barramento → CPU salva o PC e executa a rotina no trecho fixo da RAM (`0x1000`) → `MRET` devolve o fluxo ao programa. | `perifericos.c`, `cpu.c` |
| Interatividade | +2 | **Modo depurador**: passo a passo, breakpoints, ver/alterar registradores, memória e instruções carregadas, ver VRAM, simular teclas/interrupções. | `depurador.c` |
| Performance | +2 | Modo **benchmark** (sem trace, compilado com `-O2`): carrega qualquer `.hex`, mede tempo, MIPS, acessos ao barramento e faltas na cache (com e sem cache). Pronto para o benchmark do professor. | `main.c` (`--bench`) |
| Pipeline | +3 | **Modelo de temporização** de pipeline de 5 estágios (IF/ID/EX/MEM/WB) com hazards load-use e de desvio, comparando ciclos e tempo com o ciclo único (speedup). | `pipeline.c` |

Testes automáticos: **144 verificações**, todas passando (`main --testes`), também executadas no GitHub Actions a cada push.

---

## Como compilar

O único requisito é um compilador C (GCC). Não há bibliotecas externas.

### Windows

1. Instale o GCC (MinGW-w64). Opção mais simples, pelo PowerShell:
   ```powershell
   winget install -e --id BrechtSanders.WinLibs.POSIX.UCRT
   ```
   Feche e abra o terminal para o `gcc` entrar no PATH (alternativas: [MSYS2](https://www.msys2.org/) ou Code::Blocks com MinGW).
2. Compile pela raiz do repositório:
   ```powershell
   .\build.ps1
   ```
   ou manualmente, dentro da pasta `CPU`:
   ```powershell
   gcc -std=c11 -Wall -Wextra -O2 main.c cpu.c registradores.c decodificador.c ula.c barramento.c ram.c perifericos.c cache.c mmu.c pipeline.c computador.c programa.c depurador.c instrucoes/aritmeticas.c instrucoes/logicas.c instrucoes/memoria.c instrucoes/desvios.c testes/testes.c -o main.exe
   ```

### Linux / macOS

```bash
make          # gera CPU/main
make testes   # compila e roda os testes
```

## Como executar

```powershell
cd CPU
.\main.exe                     # menu
.\main.exe --testes            # 144 testes automaticos
.\main.exe --demo              # programa de teste completo (teclas simuladas)
.\main.exe --basica            # demonstracao basica passo a passo
.\main.exe ..\programas\teste_max.hex          # executa um programa .hex (tecle i / q)
.\main.exe --depurar ..\programas\teste_max.hex  # modo interativo
.\main.exe --bench             # benchmark com e sem cache
.\main.exe --bench arquivo.hex # benchmark de outro programa (ex.: o do professor)
.\main.exe -n 50 --demo        # E/S programada a cada 50 instrucoes
```

Menu:

```
1 - Demonstracao basica (passo a passo, com interrupcao)
2 - Programa de teste completo (teclas simuladas)
3 - Programa de teste interativo (tecle i / q)
4 - Entrada manual de instrucoes (hexadecimal)
5 - Executar testes automaticos
6 - Carregar e executar arquivo .hex
7 - Modo interativo (depurador) com o programa de teste
8 - Benchmark (desempenho, cache e pipeline)
9 - Configuracoes (N da VRAM, cache, teclado)
```

---

## Arquitetura

```mermaid
flowchart LR
    CPU["CPU RV32I<br/>PC · registradores · decodificador<br/>unidade de controle · ULA · MAX"]
    MMU["MMU + Cache<br/>256 linhas · 4 vias · LRU"]
    BUS{{"Barramento<br/>dados 32b · enderecos 32b · controle (L/E + IRQ)"}}
    RAM["RAM principal<br/>0x00000-0x7FFFF"]
    VRAM["VRAM<br/>0x80000-0x8FFFF"]
    ES["Perifericos (E/S mapeada)<br/>0x9FC00-0x9FFFF<br/>teclado · video"]
    TERM["Terminal"]
    CPU <--> MMU <--> BUS
    BUS <--> RAM
    BUS <--> VRAM
    BUS <--> ES
    ES -- "pedido de interrupcao (tecla i)" --> BUS
    ES -- "a cada N instrucoes: VRAM em ASCII" --> TERM
```

Ciclo de cada instrução (`cpu_step`): **busca** na RAM pelo barramento → **decodificação** (campos, imediato, sinais de controle) → **execução** na ULA → **memória** (LW/SW) → **escrita** em `rd` → **PC** (+4, desvio ou salto) → periféricos (teclado, vídeo) → **verificação de interrupção** (figura 7 do enunciado).

### Mapa de memória

| Faixa | Região | Uso no simulador |
|---|---|---|
| `0x00000–0x7FFFF` | RAM principal | programa em `0x00000` (PC do reset), rotina de interrupção em `0x01000`, dados em `0x02000`, textos em `0x03000`, pilha a partir de `0x7FFF0` |
| `0x80000–0x8FFFF` | VRAM | tela de texto 40 × 12: cada palavra é uma célula, o byte baixo é o caractere ASCII |
| `0x90000–0x9FBFF` | Reservada | qualquer acesso gera erro de barramento |
| `0x9FC00–0x9FFFF` | Periféricos | `0x9FC00` status do teclado · `0x9FC04` tecla (leitura limpa o status) · `0x9FC08` controle de vídeo (escrita mostra a VRAM) · `0x9FC0C` contador de instruções |

### Instrução especial do Grupo 7: `MAX`

O enunciado define MAX como **instrução customizada**, então ela usa o espaço de opcode reservado pelo RISC-V para extensões próprias (**custom-0**):

| Campo | funct7 | rs2 | rs1 | funct3 | rd | opcode |
|---|---|---|---|---|---|---|
| Bits | 31–25 | 24–20 | 19–15 | 14–12 | 11–7 | 6–0 |
| `MAX` | `0000000` | rs2 | rs1 | `000` | rd | `0001011` (`0x0B`) |

`MAX rd, rs1, rs2` grava em `rd` o maior entre `rs1` e `rs2`, **comparando com sinal** (ex.: `MAX(-4, 7) = 7`, `MAX(-4, -9) = -4`). Exemplo: `MAX x6, x1, x2` = `0x0020830B`.

---

## Programa de teste

`programas/teste_max.hex` (gerado pelo próprio simulador, com o assembly comentado ao lado de cada palavra) e a versão em C de referência `programas/teste_max.c`. O programa:

1. escreve o título e as instruções na VRAM com uma sub-rotina (`JAL`/`JALR`, `LW`, `SW`, `BEQ`);
2. grava o vetor `{7, -3, 42, 15, -8, 23, 0, 11}` na RAM com `SW` (imediatos negativos);
3. percorre o vetor com **`MAX`** e `ADD` em um laço (`BLT`), guardando maior (`0x2020`) e soma (`0x2024`);
4. converte os números para ASCII (subtrações sucessivas) e mostra na VRAM;
5. pede a exibição da tela pelo registrador de vídeo e fica consultando o **teclado mapeado** até `q`;
6. a tecla **`i`** gera **interrupção**: a rotina em `0x1000` salva o contexto na pilha, lê a tecla, incrementa o contador e atualiza a tela, e volta com `MRET`.

Saída (trecho de `main --demo`):

```
[E/S PROGRAMADA] VRAM 0x80000 apos 2506 instrucoes:
+----------------------------------------+
|SIMULADOR RISC-V RV32I - GRUPO 7 (MAX)  |
|                                        |
|MAIOR VALOR (MAX) = 42                  |
|SOMA DO VETOR     = 87                  |
|                                        |
|INTERRUPCOES (TECLA I): 1               |
|                                        |
|TECLE I = INTERROMPER | Q = SAIR        |
+----------------------------------------+
Parada: EBREAK (fim do programa)
MEM[0x2020] maior (MAX) = 42 | MEM[0x2024] soma = 87 | MEM[0x2028] interrupcoes = 1
```

## Benchmark (exemplo nesta máquina)

`main --bench` — bubble sort de 400 inteiros (≈ 570 mil instruções):

| | cache ligada | cache desligada |
|---|---|---|
| Leituras no barramento | 448 | 731.067 |
| Taxa de acerto da cache | 99,98 % | — |
| Desempenho | ~70 MIPS | ~63 MIPS |

Modelo de pipeline para o mesmo programa: CPI 1,56 e **speedup 2,57×** sobre o ciclo único.

---

## Estrutura do repositório

```
CPU/                    codigo-fonte do simulador (C11)
  main.c                menu e opcoes de linha de comando
  cpu.c/.h              ciclo de instrucao, PC e interrupcoes
  decodificador.c/.h    decodificacao, imediatos, unidade de controle, desmontador
  ula.c/.h              ULA (inclui MAX)
  registradores.c/.h    banco de 32 registradores (x0 = 0)
  instrucoes/           execucao por categoria
  barramento.c/.h       barramento e mapa de memoria
  ram.c/.h              RAM + VRAM
  perifericos.c/.h      teclado, video e E/S programada
  cache.c/.h, mmu.c/.h  cache de 256 linhas e MMU
  pipeline.c/.h         modelo de pipeline de 5 estagios
  depurador.c/.h        modo interativo
  programa.c/.h         programas de exemplo e arquivos .hex
  montador.h            mini montador RV32I (usado nos testes e programas)
  computador.c/.h       reset e estatisticas do sistema
  testes/               144 testes automaticos
programas/              programa de teste e benchmark (.hex) + versao em C
docs/DOCUMENTACAO.md    documentacao tecnica detalhada
Makefile, build.ps1     compilacao
```

## Histórico

O primeiro commit contém a etapa anterior do grupo (CPU com as 27 instruções e a MAX). Os commits seguintes acrescentam barramento, mapa de memória, E/S, interrupções, programa de teste e os itens bônus, mantendo a organização original em módulos.
