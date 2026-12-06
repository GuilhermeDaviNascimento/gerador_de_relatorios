#ifndef RELATORIO_H
#define RELATORIO_H

#include "entidades.h"
#include "modelo.h"

#define QUANTIDADE_RELATORIOS 8

/* Listas lidas dos arquivos de entrada */
typedef struct {
  Usuario *usuarios;
  Assinatura *assinaturas;
  Midia *midias;
  Filme *filmes;
  Serie *series;
  MidiaConsumida *consumidas;
} Dados;

extern const char *const NOMES_RELATORIOS[QUANTIDADE_RELATORIOS];

/* Monta o relatorio "tipo" (0 a QUANTIDADE_RELATORIOS-1) em listas
   dinamicas. Devolve NULL se faltar memoria. Liberar com relatorio_liberar. */
Relatorio *montar_relatorio(int tipo, const Dados *dados);

#endif
