#ifndef SAIDA_TXT_H
#define SAIDA_TXT_H

#include "modelo.h"

/* Grava o estado atual do relatorio (colunas visiveis, linhas, observacoes)
   em relatorio->caminho_txt. Devolve 1 se deu certo. */
int salvar_txt(const Relatorio *relatorio);

#endif
