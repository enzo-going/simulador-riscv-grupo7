# Compila o simulador no Windows (PowerShell).
# Requer o gcc no PATH (MinGW-w64: WinLibs ou MSYS2). Ver README.md, secao "Como compilar".
$ErrorActionPreference = 'Stop'
Set-Location (Join-Path $PSScriptRoot 'CPU')
$fontes = Get-ChildItem -Recurse -Filter *.c | ForEach-Object { Resolve-Path -Relative $_.FullName }
gcc -std=c11 -Wall -Wextra -O2 @fontes -o main.exe
if ($LASTEXITCODE -ne 0) { throw "Falha na compilacao" }
Write-Host "OK: CPU\main.exe gerado. Execute: cd CPU; .\main.exe"
