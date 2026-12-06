#ifndef MODELO_H
#define MODELO_H

/*
 * Relatorio montado em memoria, feito de listas encadeadas.
 *
 * O relatorio nao e mais escrito direto no arquivo: ele fica guardado nestas
 * listas enquanto o usuario o visualiza. Assim da para renomear, mover,
 * remover ou incluir colunas, editar celulas, inserir/remover linhas e
 * acrescentar observacoes sem rodar o programa de novo. O TXT e o desenho
 * na tela sao gerados a partir do estado atual das listas.
 */

#define MAX_CAMPOS 12

typedef enum { ALINHAR_ESQUERDA, ALINHAR_CENTRO, ALINHAR_DIREITA } Alinhamento;

typedef enum { TITULO_NORMAL, TITULO_MEDIO, TITULO_PEQUENO } TamanhoTitulo;

/* Um valor de uma linha. A lista de celulas de uma linha tem um no para cada
   campo original do relatorio, na ordem dos campos (visiveis ou nao). */
typedef struct Celula {
  char *texto;
  struct Celula *prox;
} Celula;

typedef struct Linha {
  Celula *celulas;
  struct Linha *prox;
} Linha;

/* Coluna visivel. A ordem da lista e a ordem em que aparece no relatorio.
   Remover uma coluna nao apaga os dados: as celulas continuam nas linhas e
   o campo pode ser incluido de novo. */
typedef struct Coluna {
  int campo;            /* indice do campo original (posicao da celula) */
  char *nome;           /* nome exibido no cabecalho (pode ser renomeado) */
  Alinhamento alinhamento;
  struct Coluna *prox;
} Coluna;

typedef struct Observacao {
  char *texto;
  struct Observacao *prox;
} Observacao;

typedef struct {
  char *titulo;
  char caminho_txt[160];
  char gerado_em[32];
  int quantidade_campos;
  const char *campos[MAX_CAMPOS];   /* nomes originais dos campos */
  int numericos[MAX_CAMPOS];
  Coluna *colunas;
  Linha *linhas;
  Observacao *observacoes;
  TamanhoTitulo tamanho_titulo;
  int negrito;
  int italico;
} Relatorio;

/* Texto alocado dinamicamente */
char *texto_copiar(const char *texto);
int texto_substituir(char **destino, const char *novo);
int largura_utf8(const char *texto);

/* Relatorio: comeca com todos os campos visiveis */
Relatorio *relatorio_criar(const char *titulo, const char *caminho_txt,
                           const char *const campos[], const int numericos[],
                           int quantidade);
void relatorio_liberar(Relatorio *relatorio);

/* Colunas (posicao = ordem na lista de colunas visiveis, a partir de 0) */
int relatorio_quantidade_colunas(const Relatorio *relatorio);
Coluna *relatorio_coluna(const Relatorio *relatorio, int posicao);
int relatorio_campo_visivel(const Relatorio *relatorio, int campo);
Coluna *relatorio_incluir_coluna(Relatorio *relatorio, int campo, int posicao);
int relatorio_remover_coluna(Relatorio *relatorio, int posicao);
int relatorio_mover_coluna(Relatorio *relatorio, int posicao, int deslocamento);
void relatorio_limpar_colunas(Relatorio *relatorio);

/* Linhas (valores = um texto por campo original; NULL = linha em branco) */
int relatorio_quantidade_linhas(const Relatorio *relatorio);
Linha *relatorio_linha(const Relatorio *relatorio, int posicao);
int relatorio_adicionar_linha(Relatorio *relatorio, const char *const valores[]);
Linha *relatorio_inserir_linha(Relatorio *relatorio, int posicao,
                               const char *const valores[]);
int relatorio_remover_linha(Relatorio *relatorio, int posicao);
const char *linha_valor(const Linha *linha, int campo);
int linha_alterar_valor(Linha *linha, int campo, const char *texto);

/* Observacoes (texto livre exibido no fim do relatorio) */
int relatorio_quantidade_observacoes(const Relatorio *relatorio);
Observacao *relatorio_observacao(const Relatorio *relatorio, int posicao);
int relatorio_adicionar_observacao(Relatorio *relatorio, const char *texto);
int relatorio_remover_observacao(Relatorio *relatorio, int posicao);

#endif
