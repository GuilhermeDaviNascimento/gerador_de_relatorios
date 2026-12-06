#include "relatorio.h"
#include <stdio.h>
#include <string.h>

const char *const NOMES_RELATORIOS[QUANTIDADE_RELATORIOS] = {
    "Usuários e Assinaturas",
    "Catálogo de Mídias",
    "Catálogo de Séries",
    "Catálogo de Filmes",
    "Consumo de Mídias por Usuário",
    "Consumo de Séries por Usuário",
    "Consumo de Filmes por Usuário",
    "Faturamento por Método de Pagamento"};

/* ----------------------------------------------------------- formatacao */

static void formatar_decimal(char *destino, size_t tamanho, double valor,
                             int casas) {
  snprintf(destino, tamanho, "%.*f", casas, valor);
  for (char *p = destino; *p != '\0'; p++)
    if (*p == '.')
      *p = ',';
}

/* R$ 1.006.000.000,00 */
static void formatar_moeda(char *destino, size_t tamanho, double valor) {
  char numero[64], saida[96];
  int k = 0;
  snprintf(numero, sizeof(numero), "%.2f", valor < 0 ? -valor : valor);
  char *ponto = strchr(numero, '.');
  int inteiros = (int)(ponto - numero);

  if (valor < 0)
    saida[k++] = '-';
  for (int i = 0; i < inteiros; i++) {
    if (i > 0 && (inteiros - i) % 3 == 0)
      saida[k++] = '.';
    saida[k++] = numero[i];
  }
  saida[k++] = ',';
  saida[k++] = ponto[1];
  saida[k++] = ponto[2];
  saida[k] = '\0';
  snprintf(destino, tamanho, "R$ %s", saida);
}

/* ---------------------------------------------------------------- buscas */

static Assinatura *buscar_assinatura(Assinatura *lista, int id) {
  for (; lista != NULL; lista = lista->prox)
    if (lista->id == id)
      return lista;
  return NULL;
}

static Usuario *buscar_usuario(Usuario *lista, int id) {
  for (; lista != NULL; lista = lista->prox)
    if (lista->id == id)
      return lista;
  return NULL;
}

static Midia *buscar_midia(Midia *lista, int id) {
  for (; lista != NULL; lista = lista->prox)
    if (lista->id == id)
      return lista;
  return NULL;
}

static Filme *buscar_filme(Filme *lista, int id_midia) {
  for (; lista != NULL; lista = lista->prox)
    if (lista->id_midia == id_midia)
      return lista;
  return NULL;
}

static Serie *buscar_serie(Serie *lista, int id_midia) {
  for (; lista != NULL; lista = lista->prox)
    if (lista->id_midia == id_midia)
      return lista;
  return NULL;
}

/* Acrescenta a linha; se faltar memoria, libera o relatorio inteiro. */
static void adicionar(Relatorio **relatorio, const char *const valores[]) {
  if (!relatorio_adicionar_linha(*relatorio, valores)) {
    relatorio_liberar(*relatorio);
    *relatorio = NULL;
  }
}

typedef struct {
  char id[16];
  char duracao[16];
  char avaliacao[16];
} TextosMidia;

static void textos_midia(const Midia *midia, TextosMidia *textos) {
  snprintf(textos->id, sizeof(textos->id), "%d", midia->id);
  snprintf(textos->duracao, sizeof(textos->duracao), "%d", midia->duracao);
  formatar_decimal(textos->avaliacao, sizeof(textos->avaliacao),
                   midia->avaliacao_critica, 1);
}

/* ------------------------------------------------------------ relatorios */

static Relatorio *usuarios_assinaturas(const Dados *dados) {
  const char *campos[] = {"ID",    "Nome",  "E-mail",    "CPF",
                          "Plano", "Valor", "Pagamento", "Vencimento"};
  const int numericos[] = {1, 0, 0, 0, 0, 1, 0, 0};
  Relatorio *relatorio = relatorio_criar(
      "RELATÓRIO DE USUÁRIOS E ASSINATURAS", "output/relatorio-usuarios.txt",
      campos, numericos, 8);

  for (Usuario *u = dados->usuarios; relatorio != NULL && u != NULL;
       u = u->prox) {
    Assinatura *a = buscar_assinatura(dados->assinaturas, u->id_assinatura);
    char id[16], valor[48] = "-";
    snprintf(id, sizeof(id), "%d", u->id);
    if (a != NULL)
      formatar_moeda(valor, sizeof(valor), a->valor);
    const char *valores[] = {id,
                             u->nome,
                             u->email,
                             u->cpf,
                             a != NULL ? a->tipo : "Nenhuma",
                             valor,
                             a != NULL ? a->metodo_pagamento : "-",
                             a != NULL ? a->vencimento : "-"};
    adicionar(&relatorio, valores);
  }
  return relatorio;
}

static Relatorio *catalogo_midias(const Dados *dados) {
  const char *campos[] = {"ID",        "Nome",          "Categoria",
                          "Diretor",   "Duração (min)", "Lançamento",
                          "Avaliação", "Tipo",          "Bilheteria",
                          "Episódios", "Temporadas"};
  const int numericos[] = {1, 0, 0, 0, 1, 0, 1, 0, 1, 1, 1};
  Relatorio *relatorio =
      relatorio_criar("CATÁLOGO DE MÍDIAS", "output/relatorio-midias.txt",
                      campos, numericos, 11);

  for (Midia *m = dados->midias; relatorio != NULL && m != NULL;
       m = m->prox) {
    Filme *f = buscar_filme(dados->filmes, m->id);
    Serie *s = buscar_serie(dados->series, m->id);
    TextosMidia t;
    char bilheteria[48] = "-", episodios[16] = "-", temporadas[16] = "-";
    textos_midia(m, &t);
    if (f != NULL)
      formatar_moeda(bilheteria, sizeof(bilheteria), f->bilheteria);
    if (s != NULL) {
      snprintf(episodios, sizeof(episodios), "%d", s->numero_episodios);
      snprintf(temporadas, sizeof(temporadas), "%d", s->numero_temporadas);
    }
    const char *valores[] = {t.id,
                             m->nome,
                             m->categoria,
                             m->diretor,
                             t.duracao,
                             m->data_lancamento,
                             t.avaliacao,
                             m->tipo == 'S' ? "Série" : "Filme",
                             bilheteria,
                             episodios,
                             temporadas};
    adicionar(&relatorio, valores);
  }
  return relatorio;
}

static Relatorio *catalogo_series(const Dados *dados) {
  const char *campos[] = {"ID",        "Nome",          "Categoria",
                          "Diretor",   "Duração (min)", "Lançamento",
                          "Avaliação", "Episódios",     "Temporadas"};
  const int numericos[] = {1, 0, 0, 0, 1, 0, 1, 1, 1};
  Relatorio *relatorio =
      relatorio_criar("CATÁLOGO DE SÉRIES", "output/relatorio-series.txt",
                      campos, numericos, 9);

  for (Midia *m = dados->midias; relatorio != NULL && m != NULL;
       m = m->prox) {
    Serie *s = buscar_serie(dados->series, m->id);
    if (s == NULL)
      continue;
    TextosMidia t;
    char episodios[16], temporadas[16];
    textos_midia(m, &t);
    snprintf(episodios, sizeof(episodios), "%d", s->numero_episodios);
    snprintf(temporadas, sizeof(temporadas), "%d", s->numero_temporadas);
    const char *valores[] = {t.id,       m->nome,   m->categoria,
                             m->diretor, t.duracao, m->data_lancamento,
                             t.avaliacao, episodios, temporadas};
    adicionar(&relatorio, valores);
  }
  return relatorio;
}

static Relatorio *catalogo_filmes(const Dados *dados) {
  const char *campos[] = {"ID",        "Nome",          "Categoria",
                          "Diretor",   "Duração (min)", "Lançamento",
                          "Avaliação", "Bilheteria"};
  const int numericos[] = {1, 0, 0, 0, 1, 0, 1, 1};
  Relatorio *relatorio =
      relatorio_criar("CATÁLOGO DE FILMES", "output/relatorio-filmes.txt",
                      campos, numericos, 8);

  for (Midia *m = dados->midias; relatorio != NULL && m != NULL;
       m = m->prox) {
    Filme *f = buscar_filme(dados->filmes, m->id);
    if (f == NULL)
      continue;
    TextosMidia t;
    char bilheteria[48];
    textos_midia(m, &t);
    formatar_moeda(bilheteria, sizeof(bilheteria), f->bilheteria);
    const char *valores[] = {t.id,       m->nome,   m->categoria,
                             m->diretor, t.duracao, m->data_lancamento,
                             t.avaliacao, bilheteria};
    adicionar(&relatorio, valores);
  }
  return relatorio;
}

/* tipo: 0 = todas as midias, 'F' = filmes, 'S' = series */
static Relatorio *consumo(const Dados *dados, char tipo) {
  const char *campos[] = {"Usuário", "Mídia", "Favorito", "Avaliação"};
  const int numericos[] = {0, 0, 0, 1};
  const char *titulo = "CONSUMO DE MÍDIAS POR USUÁRIO";
  const char *caminho = "output/relatorio-consumo-midias.txt";
  if (tipo == 'F') {
    titulo = "CONSUMO DE FILMES POR USUÁRIO";
    caminho = "output/relatorio-consumo-filmes.txt";
  } else if (tipo == 'S') {
    titulo = "CONSUMO DE SÉRIES POR USUÁRIO";
    caminho = "output/relatorio-consumo-series.txt";
  }
  Relatorio *relatorio =
      relatorio_criar(titulo, caminho, campos, numericos, 4);

  for (MidiaConsumida *c = dados->consumidas; relatorio != NULL && c != NULL;
       c = c->prox) {
    Usuario *u = buscar_usuario(dados->usuarios, c->id_usuario);
    Midia *m = buscar_midia(dados->midias, c->id_midia);
    if (tipo != 0 && (m == NULL || m->tipo != tipo))
      continue;
    char avaliacao[16];
    formatar_decimal(avaliacao, sizeof(avaliacao), c->avaliacao_usuario, 1);
    const char *valores[] = {u != NULL ? u->nome : "Desconhecido",
                             m != NULL ? m->nome : "Desconhecida",
                             c->favorito ? "Sim" : "Não", avaliacao};
    adicionar(&relatorio, valores);
  }
  return relatorio;
}

static Relatorio *faturamento(const Dados *dados) {
  const char *campos[] = {"Método", "Usuário", "Plano", "Valor"};
  const int numericos[] = {0, 0, 0, 1};
  Relatorio *relatorio = relatorio_criar(
      "FATURAMENTO POR MÉTODO DE PAGAMENTO", "output/relatorio-faturamento.txt",
      campos, numericos, 4);

  for (Usuario *u = dados->usuarios; relatorio != NULL && u != NULL;
       u = u->prox) {
    Assinatura *a = buscar_assinatura(dados->assinaturas, u->id_assinatura);
    if (a == NULL)
      continue;
    char valor[48];
    formatar_moeda(valor, sizeof(valor), a->valor);
    const char *valores[] = {a->metodo_pagamento, u->nome, a->tipo, valor};
    adicionar(&relatorio, valores);
  }
  return relatorio;
}

Relatorio *montar_relatorio(int tipo, const Dados *dados) {
  switch (tipo) {
  case 0:
    return usuarios_assinaturas(dados);
  case 1:
    return catalogo_midias(dados);
  case 2:
    return catalogo_series(dados);
  case 3:
    return catalogo_filmes(dados);
  case 4:
    return consumo(dados, 0);
  case 5:
    return consumo(dados, 'S');
  case 6:
    return consumo(dados, 'F');
  case 7:
    return faturamento(dados);
  default:
    return NULL;
  }
}
