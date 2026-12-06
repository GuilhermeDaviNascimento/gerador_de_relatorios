#include "saida_txt.h"
#include <stdio.h>

static void repetir(FILE *arquivo, char caractere, int vezes) {
  for (int i = 0; i < vezes; i++)
    fputc(caractere, arquivo);
}

/* Escreve o texto ocupando "largura" caracteres, conforme o alinhamento.
   Conta caracteres UTF-8, nao bytes, para os acentos nao desalinharem. */
static void escrever_alinhado(FILE *arquivo, const char *texto, int largura,
                              Alinhamento alinhamento) {
  int sobra = largura - largura_utf8(texto);
  if (sobra < 0)
    sobra = 0;
  int esquerda = 0;
  if (alinhamento == ALINHAR_DIREITA)
    esquerda = sobra;
  else if (alinhamento == ALINHAR_CENTRO)
    esquerda = sobra / 2;
  repetir(arquivo, ' ', esquerda);
  fputs(texto, arquivo);
  repetir(arquivo, ' ', sobra - esquerda);
}

static void borda_caixa(FILE *arquivo, int largura) {
  fputc('+', arquivo);
  repetir(arquivo, '-', largura + 2);
  fputs("+\n", arquivo);
}

static void linha_caixa(FILE *arquivo, const char *texto, int largura) {
  fputs("| ", arquivo);
  escrever_alinhado(arquivo, texto, largura, ALINHAR_ESQUERDA);
  fputs(" |\n", arquivo);
}

static void borda_tabela(FILE *arquivo, const int larguras[], int colunas) {
  for (int i = 0; i < colunas; i++) {
    fputc('+', arquivo);
    repetir(arquivo, '-', larguras[i] + 2);
  }
  fputs("+\n", arquivo);
}

static int maior(int a, int b) { return a > b ? a : b; }

int salvar_txt(const Relatorio *relatorio) {
  const Coluna *colunas[MAX_CAMPOS];
  int larguras[MAX_CAMPOS];
  int quantidade = 0;

  for (const Coluna *c = relatorio->colunas; c != NULL && quantidade < MAX_CAMPOS;
       c = c->prox, quantidade++) {
    colunas[quantidade] = c;
    larguras[quantidade] = largura_utf8(c->nome);
    for (const Linha *l = relatorio->linhas; l != NULL; l = l->prox)
      larguras[quantidade] =
          maior(larguras[quantidade], largura_utf8(linha_valor(l, c->campo)));
  }

  char gerado[64], total[64], item[1024];
  snprintf(gerado, sizeof(gerado), "Gerado em %s", relatorio->gerado_em);
  snprintf(total, sizeof(total), "Total de registros: %d",
           relatorio_quantidade_linhas(relatorio));

  int largura_tabela = 1;
  for (int i = 0; i < quantidade; i++)
    largura_tabela += larguras[i] + 3;
  int interna = maior(largura_tabela - 4, 30);
  interna = maior(interna, largura_utf8(relatorio->titulo));
  interna = maior(interna, largura_utf8(gerado));
  for (const Observacao *o = relatorio->observacoes; o != NULL; o = o->prox)
    interna = maior(interna, largura_utf8(o->texto) + 2);

  FILE *arquivo = fopen(relatorio->caminho_txt, "w");
  if (arquivo == NULL)
    return 0;

  borda_caixa(arquivo, interna);
  linha_caixa(arquivo, relatorio->titulo, interna);
  linha_caixa(arquivo, gerado, interna);
  borda_caixa(arquivo, interna);

  if (quantidade == 0) {
    linha_caixa(arquivo, "Nenhuma coluna selecionada", interna);
  } else {
    borda_tabela(arquivo, larguras, quantidade);
    for (int i = 0; i < quantidade; i++) {
      fputs("| ", arquivo);
      escrever_alinhado(arquivo, colunas[i]->nome, larguras[i],
                        colunas[i]->alinhamento);
      fputc(' ', arquivo);
    }
    fputs("|\n", arquivo);
    borda_tabela(arquivo, larguras, quantidade);

    for (const Linha *l = relatorio->linhas; l != NULL; l = l->prox) {
      for (int i = 0; i < quantidade; i++) {
        fputs("| ", arquivo);
        escrever_alinhado(arquivo, linha_valor(l, colunas[i]->campo),
                          larguras[i], colunas[i]->alinhamento);
        fputc(' ', arquivo);
      }
      fputs("|\n", arquivo);
    }
    borda_tabela(arquivo, larguras, quantidade);
  }

  borda_caixa(arquivo, interna);
  if (relatorio->linhas == NULL)
    linha_caixa(arquivo, "Nenhum registro encontrado", interna);
  linha_caixa(arquivo, total, interna);
  borda_caixa(arquivo, interna);

  if (relatorio->observacoes != NULL) {
    linha_caixa(arquivo, "Observações:", interna);
    for (const Observacao *o = relatorio->observacoes; o != NULL; o = o->prox) {
      snprintf(item, sizeof(item), "- %s", o->texto);
      linha_caixa(arquivo, item, interna);
    }
    borda_caixa(arquivo, interna);
  }

  int erro = ferror(arquivo);
  if (fclose(arquivo) != 0)
    erro = 1;
  return !erro;
}
