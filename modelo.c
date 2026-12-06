#include "modelo.h"
#include "leitura.h"
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* ------------------------------------------------------------------ texto */

char *texto_copiar(const char *texto) {
  if (texto == NULL)
    texto = "";
  size_t tamanho = strlen(texto) + 1;
  char *copia = alocar(tamanho);
  if (copia != NULL)
    memcpy(copia, texto, tamanho);
  return copia;
}

int texto_substituir(char **destino, const char *novo) {
  char *copia = texto_copiar(novo);
  if (copia == NULL)
    return 0;
  free(*destino);
  *destino = copia;
  return 1;
}

/* Quantidade de caracteres (nao de bytes) de um texto UTF-8 */
int largura_utf8(const char *texto) {
  int quantidade = 0;
  for (; *texto != '\0'; texto++)
    if (((unsigned char)*texto & 0xC0) != 0x80)
      quantidade++;
  return quantidade;
}

/* ---------------------------------------------------------------- colunas */

int relatorio_quantidade_colunas(const Relatorio *relatorio) {
  int quantidade = 0;
  for (const Coluna *c = relatorio->colunas; c != NULL; c = c->prox)
    quantidade++;
  return quantidade;
}

Coluna *relatorio_coluna(const Relatorio *relatorio, int posicao) {
  if (posicao < 0)
    return NULL;
  Coluna *coluna = relatorio->colunas;
  while (coluna != NULL && posicao-- > 0)
    coluna = coluna->prox;
  return coluna;
}

int relatorio_campo_visivel(const Relatorio *relatorio, int campo) {
  for (const Coluna *c = relatorio->colunas; c != NULL; c = c->prox)
    if (c->campo == campo)
      return 1;
  return 0;
}

/* Insere a coluna do campo na posicao pedida (posicao maior que a lista
   coloca no fim). "elo" aponta para o ponteiro que sera religado: o inicio
   da lista ou o campo prox do no anterior. */
Coluna *relatorio_incluir_coluna(Relatorio *relatorio, int campo,
                                 int posicao) {
  if (campo < 0 || campo >= relatorio->quantidade_campos ||
      relatorio_campo_visivel(relatorio, campo))
    return NULL;

  Coluna *nova = alocar(sizeof(Coluna));
  if (nova == NULL)
    return NULL;
  nova->nome = texto_copiar(relatorio->campos[campo]);
  if (nova->nome == NULL) {
    free(nova);
    return NULL;
  }
  nova->campo = campo;
  nova->alinhamento =
      relatorio->numericos[campo] ? ALINHAR_DIREITA : ALINHAR_ESQUERDA;

  Coluna **elo = &relatorio->colunas;
  while (*elo != NULL && posicao-- > 0)
    elo = &(*elo)->prox;
  nova->prox = *elo;
  *elo = nova;
  return nova;
}

int relatorio_remover_coluna(Relatorio *relatorio, int posicao) {
  if (posicao < 0)
    return 0;
  Coluna **elo = &relatorio->colunas;
  while (*elo != NULL && posicao-- > 0)
    elo = &(*elo)->prox;

  Coluna *alvo = *elo;
  if (alvo == NULL)
    return 0;
  *elo = alvo->prox;
  free(alvo->nome);
  free(alvo);
  return 1;
}

/* Tira o no da lista e o religa "deslocamento" posicoes adiante (negativo =
   para tras). Devolve a nova posicao da coluna. */
int relatorio_mover_coluna(Relatorio *relatorio, int posicao,
                           int deslocamento) {
  int total = relatorio_quantidade_colunas(relatorio);
  int destino = posicao + deslocamento;
  if (posicao < 0 || posicao >= total || destino < 0 || destino >= total)
    return posicao;

  Coluna **elo = &relatorio->colunas;
  for (int i = 0; i < posicao; i++)
    elo = &(*elo)->prox;
  Coluna *no = *elo;
  *elo = no->prox;

  elo = &relatorio->colunas;
  for (int i = 0; i < destino; i++)
    elo = &(*elo)->prox;
  no->prox = *elo;
  *elo = no;
  return destino;
}

void relatorio_limpar_colunas(Relatorio *relatorio) {
  while (relatorio->colunas != NULL)
    relatorio_remover_coluna(relatorio, 0);
}

/* ----------------------------------------------------------------- linhas */

static void liberar_linha(Linha *linha) {
  Celula *celula = linha->celulas;
  while (celula != NULL) {
    Celula *proxima = celula->prox;
    free(celula->texto);
    free(celula);
    celula = proxima;
  }
  free(linha);
}

static Linha *nova_linha(int quantidade, const char *const valores[]) {
  Linha *linha = alocar(sizeof(Linha));
  if (linha == NULL)
    return NULL;
  linha->celulas = NULL;
  linha->prox = NULL;

  Celula **fim = &linha->celulas;
  for (int i = 0; i < quantidade; i++) {
    Celula *celula = alocar(sizeof(Celula));
    if (celula == NULL) {
      liberar_linha(linha);
      return NULL;
    }
    celula->prox = NULL;
    celula->texto = texto_copiar(valores != NULL ? valores[i] : "");
    if (celula->texto == NULL) {
      free(celula);
      liberar_linha(linha);
      return NULL;
    }
    *fim = celula;
    fim = &celula->prox;
  }
  return linha;
}

int relatorio_quantidade_linhas(const Relatorio *relatorio) {
  int quantidade = 0;
  for (const Linha *l = relatorio->linhas; l != NULL; l = l->prox)
    quantidade++;
  return quantidade;
}

Linha *relatorio_linha(const Relatorio *relatorio, int posicao) {
  if (posicao < 0)
    return NULL;
  Linha *linha = relatorio->linhas;
  while (linha != NULL && posicao-- > 0)
    linha = linha->prox;
  return linha;
}

Linha *relatorio_inserir_linha(Relatorio *relatorio, int posicao,
                               const char *const valores[]) {
  Linha *nova = nova_linha(relatorio->quantidade_campos, valores);
  if (nova == NULL)
    return NULL;

  Linha **elo = &relatorio->linhas;
  while (*elo != NULL && posicao-- > 0)
    elo = &(*elo)->prox;
  nova->prox = *elo;
  *elo = nova;
  return nova;
}

int relatorio_adicionar_linha(Relatorio *relatorio,
                              const char *const valores[]) {
  return relatorio_inserir_linha(relatorio, INT_MAX, valores) != NULL;
}

int relatorio_remover_linha(Relatorio *relatorio, int posicao) {
  if (posicao < 0)
    return 0;
  Linha **elo = &relatorio->linhas;
  while (*elo != NULL && posicao-- > 0)
    elo = &(*elo)->prox;

  Linha *alvo = *elo;
  if (alvo == NULL)
    return 0;
  *elo = alvo->prox;
  liberar_linha(alvo);
  return 1;
}

static Celula *celula_do_campo(const Linha *linha, int campo) {
  if (linha == NULL || campo < 0)
    return NULL;
  Celula *celula = linha->celulas;
  while (celula != NULL && campo-- > 0)
    celula = celula->prox;
  return celula;
}

const char *linha_valor(const Linha *linha, int campo) {
  Celula *celula = celula_do_campo(linha, campo);
  return celula != NULL ? celula->texto : "";
}

int linha_alterar_valor(Linha *linha, int campo, const char *texto) {
  Celula *celula = celula_do_campo(linha, campo);
  return celula != NULL && texto_substituir(&celula->texto, texto);
}

/* ------------------------------------------------------------ observacoes */

int relatorio_quantidade_observacoes(const Relatorio *relatorio) {
  int quantidade = 0;
  for (const Observacao *o = relatorio->observacoes; o != NULL; o = o->prox)
    quantidade++;
  return quantidade;
}

Observacao *relatorio_observacao(const Relatorio *relatorio, int posicao) {
  if (posicao < 0)
    return NULL;
  Observacao *observacao = relatorio->observacoes;
  while (observacao != NULL && posicao-- > 0)
    observacao = observacao->prox;
  return observacao;
}

int relatorio_adicionar_observacao(Relatorio *relatorio, const char *texto) {
  Observacao *nova = alocar(sizeof(Observacao));
  if (nova == NULL)
    return 0;
  nova->texto = texto_copiar(texto);
  if (nova->texto == NULL) {
    free(nova);
    return 0;
  }
  nova->prox = NULL;

  Observacao **elo = &relatorio->observacoes;
  while (*elo != NULL)
    elo = &(*elo)->prox;
  *elo = nova;
  return 1;
}

int relatorio_remover_observacao(Relatorio *relatorio, int posicao) {
  if (posicao < 0)
    return 0;
  Observacao **elo = &relatorio->observacoes;
  while (*elo != NULL && posicao-- > 0)
    elo = &(*elo)->prox;

  Observacao *alvo = *elo;
  if (alvo == NULL)
    return 0;
  *elo = alvo->prox;
  free(alvo->texto);
  free(alvo);
  return 1;
}

/* -------------------------------------------------------------- relatorio */

Relatorio *relatorio_criar(const char *titulo, const char *caminho_txt,
                           const char *const campos[], const int numericos[],
                           int quantidade) {
  if (quantidade < 1 || quantidade > MAX_CAMPOS)
    return NULL;

  Relatorio *relatorio = alocar(sizeof(Relatorio));
  if (relatorio == NULL)
    return NULL;
  memset(relatorio, 0, sizeof(*relatorio));

  relatorio->titulo = texto_copiar(titulo);
  if (relatorio->titulo == NULL) {
    free(relatorio);
    return NULL;
  }
  snprintf(relatorio->caminho_txt, sizeof(relatorio->caminho_txt), "%s",
           caminho_txt);

  time_t agora = time(NULL);
  struct tm *data = localtime(&agora);
  if (data != NULL)
    strftime(relatorio->gerado_em, sizeof(relatorio->gerado_em),
             "%d/%m/%Y %H:%M", data);

  relatorio->quantidade_campos = quantidade;
  for (int i = 0; i < quantidade; i++) {
    relatorio->campos[i] = campos[i];
    relatorio->numericos[i] = numericos[i];
  }
  for (int i = 0; i < quantidade; i++) {
    if (relatorio_incluir_coluna(relatorio, i, i) == NULL) {
      relatorio_liberar(relatorio);
      return NULL;
    }
  }
  relatorio->tamanho_titulo = TITULO_NORMAL;
  return relatorio;
}

void relatorio_liberar(Relatorio *relatorio) {
  if (relatorio == NULL)
    return;
  relatorio_limpar_colunas(relatorio);
  while (relatorio->linhas != NULL)
    relatorio_remover_linha(relatorio, 0);
  while (relatorio->observacoes != NULL)
    relatorio_remover_observacao(relatorio, 0);
  free(relatorio->titulo);
  free(relatorio);
}
