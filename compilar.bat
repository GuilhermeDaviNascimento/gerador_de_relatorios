@echo off
rem Compila o gerador no Windows. Precisa de um GCC 64 bits (WinLibs,
rem w64devkit ou MSYS2 UCRT64): a Raylib em lib\raylib e de 64 bits.
rem Para usar outro gcc: set GCC=C:\caminho\gcc.exe  e rode de novo.
setlocal
if "%GCC%"=="" set GCC=gcc
for /f %%m in ('"%GCC%" -dumpmachine') do set ALVO=%%m
echo %ALVO% | findstr /b "x86_64" >nul
if errorlevel 1 (
  echo O gcc encontrado gera %ALVO%. Use um GCC 64 bits ^(x86_64^).
  exit /b 1
)
"%GCC%" -Wall -Wextra -O2 main.c leitura.c modelo.c relatorio.c saida_txt.c grafico.c interface.c -Ilib/raylib/include -Llib/raylib/lib -lraylib -lopengl32 -lgdi32 -lwinmm -o gerador.exe
if errorlevel 1 exit /b 1
echo Pronto: gerador.exe
