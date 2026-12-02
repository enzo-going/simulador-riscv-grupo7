SIMULADOR DIDATICO DE CPU RV32I - VERSAO AMPLIADA

ORGANIZACAO
CPU/
  main.c                 Menu, demonstracao e entrada manual
  cpu.c / cpu.h          Ciclo Fetch, Decode, Execute, Memory, Write Back e PC
  registradores.c / .h   Banco de 32 registradores (x0 fixo em zero)
  decodificador.c / .h   Decodificacao das instrucoes e imediatos
  ula.c / ula.h          Operacoes aritmeticas, logicas e comparacoes
  instrucoes/            Execucao por categoria
  testes/                Testes automaticos de decodificacao e ULA

COMPILAR (PowerShell, dentro da pasta CPU):
gcc -std=c11 -Wall -Wextra -g3 main.c cpu.c registradores.c decodificador.c ula.c instrucoes/aritmeticas.c instrucoes/logicas.c instrucoes/memoria.c instrucoes/desvios.c testes/testes.c -o main.exe

EXECUTAR:
.\main.exe

MENU
1 - Demonstracao automatica
2 - Entrada manual de instrucoes em hexadecimal (0 encerra)
3 - Testes automaticos

INSTRUCOES IMPLEMENTADAS
Tipo R: ADD, SUB, SLL, SLT, SLTU, XOR, SRL, SRA, OR, AND
Tipo I: ADDI, SLTI, SLTIU, XORI, ORI, ANDI, SLLI, SRLI, SRAI
Memoria: LW, SW
Branch: BEQ, BNE, BLT, BGE, BLTU, BGEU
Especial do grupo: MAX

CODIFICACAO DA INSTRUCAO MAX
Como MAX e customizada, o enunciado nao define um codigo de maquina universal.
Este projeto escolhe opcode custom-0 = 0x0B, formato semelhante ao R,
funct3=000 e funct7=0000000. Campos rd, rs1 e rs2 seguem as posicoes do Tipo R.
MAX rd, rs1, rs2 grava em rd o maior dos valores interpretados COM SINAL.

INTERRUPCAO DIDATICA
A CPU possui uma solicitacao de interrupcao, salva o PC, executa uma rotina
simulada (incrementa x31) e restaura o PC salvo. A demonstracao automatica
solicita uma interrupcao apos a quarta instrucao.
Isto demonstra o fluxo de interrupcao/retorno, mas ainda nao implementa CSRs,
mtvec, mepc, mstatus ou uma rotina de interrupcao codificada em instrucoes.

LIMITACOES / PROXIMAS ETAPAS
- Memoria atual e uma memoria didatica pequena de 256 palavras (1 KiB), usada
  para LW/SW. Ainda NAO e a RAM/VRAM mapeada do enunciado.
- Ainda nao existe barramento de dados, enderecos e controle.
- Ainda nao existe E/S programada que leia VRAM e imprima ASCII a cada N instrucoes.
- Ainda falta confirmar se a instrucao especial MAX deve usar outra codificacao
  definida pelo professor; a codificacao custom-0 acima e uma convencao do grupo.
- Os testes automaticos verificam todas as decodificacoes, mais verificacoes
  selecionadas da ULA. A demonstracao manual/automatica permite testar execucao.
- O simulador e didatico; nao e uma implementacao integral/certificada da ISA.
