#ifndef GRAFICO_H
#define GRAFICO_H

/*
 * Camada grafica sobre a Raylib: retangulos, textos, botoes, menus e caixas
 * de dialogo. Toda a interface e desenhada com estes comandos.
 */

#include "raylib.h"

/* Cores definidas pelo programa: tema preto e vermelho */
#define COR_FUNDO    (Color){ 20,  20,  20, 255} /* fundo das telas */
#define COR_PAPEL    (Color){ 28,  28,  28, 255} /* paineis, caixas, tabela */
#define COR_BARRA    (Color){  0,   0,   0, 255} /* barras do topo e rodape */
#define COR_TINTA    (Color){229, 229, 229, 255} /* texto principal */
#define COR_SUAVE    (Color){140, 140, 140, 255} /* texto secundario */
#define COR_PRIMARIA (Color){229,   9,  20, 255} /* vermelho */
#define COR_CLARA    (Color){255, 255, 255, 255}
#define COR_BORDA    (Color){ 64,  64,  64, 255}
#define COR_ZEBRA    (Color){ 36,  36,  36, 255}
#define COR_REALCE   (Color){ 74,  16,  20, 255} /* linha selecionada */
#define COR_ALERTA   (Color){245, 179,  66, 255}

#define ALTURA_TOPO   56
#define ALTURA_RODAPE 34

/* Botao / opcao de menu: retangulo com largura, altura, cor da linha, cor da
   area e cor do texto. Quando ativo, area e texto trocam de cor. */
typedef struct {
  Rectangle area;
  float espessura;
  Color cor_linha;
  Color cor_area;
  Color cor_texto;
  float tamanho_fonte;
  int alinhamento; /* 0 = esquerda, 1 = centro, 2 = direita */
  float margem;
  const char *texto;
} Botao;

/* Funcao que redesenha a tela de baixo enquanto um menu ou dialogo esta
   aberto por cima. */
typedef void (*DesenharFundo)(void *contexto);

void grafico_iniciar(int largura, int altura, const char *titulo);
void grafico_encerrar(void);
int janela_fechada(void);
int tecla(int codigo); /* apertada agora ou repetindo (segurada) */
int tecla_enter(void);

void desenhar_retangulo(Rectangle area, float espessura, Color cor_linha,
                        Color cor_area);
void desenhar_texto(const char *texto, float x, float y, float tamanho,
                    int negrito, int italico, Color cor);
float medir_texto(const char *texto, float tamanho, int negrito, int italico);
void desenhar_texto_alinhado(const char *texto, Rectangle area,
                             int alinhamento, float margem, float tamanho,
                             int negrito, int italico, Color cor);
void desenhar_seta(float x, float y, float tamanho, Color cor);

/* Texto em fonte de largura fixa (para mostrar os TXT salvos alinhados) */
void desenhar_texto_mono(const char *texto, float x, float y, float tamanho,
                         Color cor);
float largura_caractere_mono(float tamanho);

Botao criar_botao(float x, float y, float largura, float altura,
                  const char *texto);
void desenhar_botao(const Botao *botao, int ativo);
void desenhar_painel(Rectangle area, const char *titulo);
void desenhar_moldura_tela(const char *titulo, const char *dicas);

/* Menu vertical sobre a tela atual. Devolve a opcao escolhida com Enter ou
   -1 se o usuario apertar Esc. */
int menu_popup(const char *titulo, const char *const opcoes[], int quantidade,
               int inicial, DesenharFundo fundo, void *contexto);

/* Caixa de digitacao. "destino" ja vem com o texto inicial. Devolve 1 se o
   usuario confirmou com Enter (e destino foi atualizado) ou 0 com Esc. */
int dialogo_texto(const char *pergunta, char *destino, int capacidade,
                  DesenharFundo fundo, void *contexto);

void dialogo_mensagem(const char *mensagem, DesenharFundo fundo,
                      void *contexto);

#endif
