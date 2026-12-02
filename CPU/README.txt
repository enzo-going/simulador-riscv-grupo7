SIMULADOR DE COMPUTADOR RISC-V RV32I - GRUPO 7 (INSTRUCAO ESPECIAL MAX)

Documentacao completa: ../README.md e ../docs/DOCUMENTACAO.md

ORGANIZACAO
CPU/
  main.c                 Menu, demonstracoes, entrada manual, benchmark e opcoes de linha de comando
  cpu.c / cpu.h          Ciclo Fetch, Decode, Execute, Memory, Write Back, PC e ciclo de interrupcao
  registradores.c / .h   Banco de 32 registradores (x0 fixo em zero)
  decodificador.c / .h   Decodificacao, imediatos, unidade de controle e desmontador
  ula.c / ula.h          Operacoes aritmeticas, logicas e comparacoes (inclui MAX)
  instrucoes/            Execucao por categoria (aritmeticas, logicas, memoria, desvios/saltos)
  barramento.c / .h      Barramento de dados, enderecos e controle + mapa de memoria
  ram.c / ram.h          RAM principal (0x00000-0x7FFFF) e VRAM (0x80000-0x8FFFF)
  perifericos.c / .h     E/S mapeada (teclado, video) e E/S programada (VRAM -> terminal)
  mmu.c / cache.c        MMU e cache de 256 linhas (4 vias, LRU, write-through)
  pipeline.c / .h        Modelo de pipeline de 5 estagios (ciclos, hazards, speedup)
  depurador.c / .h       Modo interativo (passo a passo, breakpoints, editar memoria)
  programa.c / .h        Programas de exemplo, carga e exportacao de arquivos .hex
  montador.h             Mini montador (gera codigo de maquina RV32I)
  computador.c / .h      Liga todos os blocos (reset e estatisticas)
  testes/                Testes automaticos (144 verificacoes)

COMPILAR (PowerShell, dentro da pasta CPU):
gcc -std=c11 -Wall -Wextra -O2 main.c cpu.c registradores.c decodificador.c ula.c barramento.c ram.c perifericos.c cache.c mmu.c pipeline.c computador.c programa.c depurador.c instrucoes/aritmeticas.c instrucoes/logicas.c instrucoes/memoria.c instrucoes/desvios.c testes/testes.c -o main.exe

EXECUTAR:
.\main.exe              (menu)
.\main.exe --testes     (testes automaticos)
.\main.exe --demo       (programa de teste completo)

CODIFICACAO DA INSTRUCAO MAX (Grupo 7, instrucao customizada)
opcode custom-0 = 0x0B, formato R, funct3=000 e funct7=0000000.
MAX rd, rs1, rs2 grava em rd o maior dos valores interpretados COM SINAL.
