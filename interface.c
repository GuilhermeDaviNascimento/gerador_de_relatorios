#include "interface.h"
#include "grafico.h"
#include "leitura.h"
#include "saida_txt.h"
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* Medidas da tabela na tela */
#define TAM_TEXTO 18.0f
#define ALTURA_CABECALHO 38.0f
#define ALTURA_LINHA 32.0f
#define MARGEM_CELULA 12.0f
#define MARGEM_DOCUMENTO 32.0f

static const float TAMANHOS_TITULO[] = {34.0f, 27.0f, 21.0f};
static const char *const OPCOES_TAMANHO[] = {"Normal", "Médio", "Pequeno"};
static const char *const OPCOES_SIM_NAO[] = {"Sim", "Não"};
static const char *const OPCOES_ALINHAMENTO[] = {"Esquerda", "Centro",
                                                 "Direita"};

/* ======================================================= menu principal */

#define OPCAO_SALVOS QUANTIDADE_RELATORIOS
#define OPCAO_SAIR (QUANTIDADE_RELATORIOS + 1)

static int tela_menu_principal(int inicial) {
  const int total = OPCAO_SAIR + 1;
  const float largura = 600, altura_opcao = 40, espaco = 7;
  int ativo = inicial;
  char rotulos[OPCAO_SAIR + 1][96];

  for (int i = 0; i < total; i++) {
    const char *nome = i < QUANTIDADE_RELATORIOS ? NOMES_RELATORIOS[i]
                       : i == OPCAO_SALVOS        ? "Relatórios salvos (TXT)"
                                                  : "Sair";
    snprintf(rotulos[i], sizeof(rotulos[i]), "%d    %s", i + 1, nome);
  }

  while (!janela_fechada()) {
    float w = (float)GetScreenWidth(), h = (float)GetScreenHeight();
    float bloco = total * (altura_opcao + espaco) - espaco;
    float y0 = ALTURA_TOPO + (h - ALTURA_TOPO - ALTURA_RODAPE - bloco) / 2 + 20;

    BeginDrawing();
    ClearBackground(COR_FUNDO);
    desenhar_moldura_tela(
        "Menu principal",
        "Setas: escolher a opção  ·  Enter: abrir  ·  Esc: ir para Sair");
    desenhar_texto_alinhado("Escolha o relatório",
                            (Rectangle){0, y0 - 52, w, 30}, 1, 0, 24, 1, 0,
                            COR_TINTA);
    for (int i = 0; i < total; i++) {
      Botao opcao = criar_botao((w - largura) / 2,
                                y0 + i * (altura_opcao + espaco), largura,
                                altura_opcao, rotulos[i]);
      opcao.alinhamento = 0;
      desenhar_botao(&opcao, i == ativo);
    }
    desenhar_texto_alinhado(
        "Equipe: Vinícius Miranda, Guilherme Davi, João Carvalho, Mário Maux "
        "e Nayson Honorato",
        (Rectangle){0, h - ALTURA_RODAPE - 30, w, 24}, 1, 0, 14, 0, 0,
        COR_SUAVE);
    EndDrawing();

    if (tecla(KEY_UP))
      ativo = (ativo + total - 1) % total;
    if (tecla(KEY_DOWN))
      ativo = (ativo + 1) % total;
    if (IsKeyPressed(KEY_ESCAPE))
      ativo = total - 1;
    if (tecla_enter())
      return ativo;
  }
  return -1;
}

/* ===================================================== escolha de campos */

static void desenhar_caixa_marcacao(float x, float y, int marcado,
                                    Color cor) {
  DrawRectangleLinesEx((Rectangle){x, y, 18, 18}, 2, cor);
  if (marcado)
    DrawRectangleRec((Rectangle){x + 4, y + 4, 10, 10}, cor);
}

/* Devolve 1 para seguir adiante ou 0 para voltar ao menu principal */
static int tela_campos(Relatorio *relatorio) {
  const int n = relatorio->quantidade_campos;
  const float largura = 460, altura_opcao = 32, espaco = 4;
  int marcado[MAX_CAMPOS];
  int foco = 0;  /* 0..n-1 = campos; n = linha dos botoes */
  int botao = 0; /* 0 = Continuar, 1 = Voltar */
  const char *aviso = NULL;

  for (int i = 0; i < n; i++)
    marcado[i] = relatorio_campo_visivel(relatorio, i);

  while (!janela_fechada()) {
    float w = (float)GetScreenWidth();
    float x = (w - largura) / 2;
    float y0 = ALTURA_TOPO + 100;
    float y_botoes = y0 + n * (altura_opcao + espaco) + 18;

    BeginDrawing();
    ClearBackground(COR_FUNDO);
    desenhar_moldura_tela("Passo 1 de 2: campos",
                          "Setas: mover  ·  Enter ou Espaço: marcar/desmarcar  "
                          "·  Esc: voltar ao menu");
    desenhar_texto_alinhado(relatorio->titulo,
                            (Rectangle){0, ALTURA_TOPO + 22, w, 30}, 1, 0, 24,
                            1, 0, COR_TINTA);
    desenhar_texto_alinhado("Marque os campos que vão aparecer no relatório",
                            (Rectangle){0, ALTURA_TOPO + 54, w, 24}, 1, 0, 17,
                            0, 0, COR_SUAVE);

    for (int i = 0; i < n; i++) {
      Botao opcao = criar_botao(x, y0 + i * (altura_opcao + espaco), largura,
                                altura_opcao, relatorio->campos[i]);
      opcao.alinhamento = 0;
      opcao.margem = 46;
      opcao.tamanho_fonte = 18;
      opcao.espessura = 1;
      desenhar_botao(&opcao, foco == i);
      desenhar_caixa_marcacao(x + 16, opcao.area.y + 7, marcado[i],
                              foco == i ? COR_PAPEL : COR_PRIMARIA);
    }

    Botao continuar = criar_botao(x, y_botoes, 220, 44, "Continuar");
    Botao voltar = criar_botao(x + largura - 220, y_botoes, 220, 44, "Voltar");
    desenhar_botao(&continuar, foco == n && botao == 0);
    desenhar_botao(&voltar, foco == n && botao == 1);
    if (aviso != NULL)
      desenhar_texto_alinhado(aviso, (Rectangle){0, y_botoes + 54, w, 24}, 1,
                              0, 17, 1, 0, COR_ALERTA);
    EndDrawing();

    if (tecla(KEY_UP))
      foco = (foco + n) % (n + 1);
    if (tecla(KEY_DOWN))
      foco = (foco + 1) % (n + 1);
    if (foco == n && (tecla(KEY_LEFT) || tecla(KEY_RIGHT)))
      botao = 1 - botao;
    if (IsKeyPressed(KEY_ESCAPE))
      return 0;

    int confirmar = tecla_enter() || IsKeyPressed(KEY_SPACE);
    if (!confirmar)
      continue;
    if (foco < n) {
      marcado[foco] = !marcado[foco];
      aviso = NULL;
      continue;
    }
    if (botao == 1)
      return 0;

    int quantidade = 0;
    for (int i = 0; i < n; i++)
      quantidade += marcado[i];
    if (quantidade == 0) {
      aviso = "Marque ao menos um campo.";
      continue;
    }
    relatorio_limpar_colunas(relatorio);
    for (int i = 0, posicao = 0; i < n; i++)
      if (marcado[i] && relatorio_incluir_coluna(relatorio, i, posicao) != NULL)
        posicao++;
    return 1;
  }
  return 0;
}

/* ============================================================ formatacao */

static void desenhar_previa(Rectangle area, int tamanho, int negrito,
                            int italico) {
  desenhar_painel(area, "Prévia");
  float x = area.x + 24, y = area.y + 64;
  float tam_titulo = TAMANHOS_TITULO[tamanho];
  float largura = area.width - 48;

  Rectangle caixa = {x, y, largura, tam_titulo + 28};
  desenhar_retangulo(caixa, 2, COR_PRIMARIA, COR_PAPEL);
  BeginScissorMode((int)caixa.x, (int)caixa.y, (int)caixa.width,
                   (int)caixa.height);
  desenhar_texto("Título do relatório", x + 14, y + 14, tam_titulo, negrito,
                 italico, COR_PRIMARIA);
  EndScissorMode();

  const char *celulas[3][2] = {
      {"Nome", "Plano"}, {"Ana Silva", "Premium"}, {"Carlos Eduardo", "Básico"}};
  float y_tabela = caixa.y + caixa.height + 18;
  float metade = largura / 2;
  for (int l = 0; l < 3; l++) {
    float altura = l == 0 ? ALTURA_CABECALHO : ALTURA_LINHA;
    float yl = l == 0 ? y_tabela
                      : y_tabela + ALTURA_CABECALHO + (l - 1) * ALTURA_LINHA;
    for (int c = 0; c < 2; c++) {
      Rectangle celula = {x + c * metade, yl, metade, altura};
      DrawRectangleRec(celula, l == 0 ? COR_PRIMARIA
                                      : (l % 2 == 0 ? COR_ZEBRA : COR_PAPEL));
      desenhar_texto_alinhado(celulas[l][c], celula, 0, MARGEM_CELULA,
                              TAM_TEXTO, l == 0 ? 1 : negrito, italico,
                              l == 0 ? COR_CLARA : COR_TINTA);
    }
  }
  float altura_tabela = ALTURA_CABECALHO + 2 * ALTURA_LINHA;
  DrawLineEx((Vector2){x + metade, y_tabela},
             (Vector2){x + metade, y_tabela + altura_tabela}, 1, COR_BORDA);
  DrawLineEx((Vector2){x, y_tabela + ALTURA_CABECALHO + ALTURA_LINHA},
             (Vector2){x + largura, y_tabela + ALTURA_CABECALHO + ALTURA_LINHA},
             1, COR_BORDA);
  DrawRectangleLinesEx((Rectangle){x, y_tabela, largura, altura_tabela}, 2,
                       COR_PRIMARIA);
}

/* Pergunta tamanho do titulo, negrito e italico. Devolve 1 se o usuario
   confirmou (valores gravados no relatorio) ou 0 se voltou. */
static int tela_formatacao(Relatorio *relatorio, const char *rotulo_confirmar,
                           const char *passo) {
  int escolha[3] = {(int)relatorio->tamanho_titulo, relatorio->negrito ? 0 : 1,
                    relatorio->italico ? 0 : 1};
  const int quantidade_opcoes[3] = {3, 2, 2};
  const char *const *opcoes[3] = {OPCOES_TAMANHO, OPCOES_SIM_NAO,
                                  OPCOES_SIM_NAO};
  const char *perguntas[3] = {"Tamanho do título",
                              "O texto do relatório deve ficar em negrito?",
                              "O texto do relatório deve ficar em itálico?"};
  int foco = 0;  /* 0..2 = perguntas; 3 = botoes */
  int botao = 0; /* 0 = confirmar, 1 = voltar */

  while (!janela_fechada()) {
    float w = (float)GetScreenWidth(), h = (float)GetScreenHeight();
    float x = 90, y0 = ALTURA_TOPO + 96, passo_y = 104;

    BeginDrawing();
    ClearBackground(COR_FUNDO);
    desenhar_moldura_tela(passo,
                          "Setas cima/baixo: pergunta  ·  Setas laterais: "
                          "opção  ·  Enter: confirmar  ·  Esc: voltar");
    desenhar_texto("Formatação do relatório", x - 30, ALTURA_TOPO + 30, 26, 1,
                   0, COR_TINTA);

    for (int p = 0; p < 3; p++) {
      float y = y0 + p * passo_y;
      if (foco == p)
        desenhar_seta(x - 34, y + 12, 18, COR_PRIMARIA);
      desenhar_texto(perguntas[p], x, y, 19, foco == p, 0,
                     foco == p ? COR_PRIMARIA : COR_TINTA);
      for (int o = 0; o < quantidade_opcoes[p]; o++) {
        Botao opcao = criar_botao(x + o * 140, y + 34, 128, 42, opcoes[p][o]);
        opcao.espessura = foco == p ? 3 : 1;
        desenhar_botao(&opcao, escolha[p] == o);
      }
    }

    float y_botoes = y0 + 3 * passo_y + 14;
    if (foco == 3)
      desenhar_seta(x - 34, y_botoes + 22, 18, COR_PRIMARIA);
    Botao confirmar = criar_botao(x, y_botoes, 230, 46, rotulo_confirmar);
    Botao voltar = criar_botao(x + 250, y_botoes, 160, 46, "Voltar");
    desenhar_botao(&confirmar, foco == 3 && botao == 0);
    desenhar_botao(&voltar, foco == 3 && botao == 1);

    float x_previa = fmaxf(x + 500, w * 0.52f);
    desenhar_previa((Rectangle){x_previa, ALTURA_TOPO + 40, w - x_previa - 50,
                                fminf(400, h - ALTURA_TOPO - ALTURA_RODAPE - 80)},
                    escolha[0], escolha[1] == 0, escolha[2] == 0);
    EndDrawing();

    if (tecla(KEY_UP))
      foco = (foco + 3) % 4;
    if (tecla(KEY_DOWN))
      foco = (foco + 1) % 4;
    if (foco < 3) {
      int n = quantidade_opcoes[foco];
      if (tecla(KEY_LEFT))
        escolha[foco] = (escolha[foco] + n - 1) % n;
      if (tecla(KEY_RIGHT))
        escolha[foco] = (escolha[foco] + 1) % n;
    } else if (tecla(KEY_LEFT) || tecla(KEY_RIGHT)) {
      botao = 1 - botao;
    }
    if (IsKeyPressed(KEY_ESCAPE))
      return 0;
    if (tecla_enter()) {
      if (foco < 3) {
        foco++;
      } else if (botao == 1) {
        return 0;
      } else {
        relatorio->tamanho_titulo = (TamanhoTitulo)escolha[0];
        relatorio->negrito = escolha[1] == 0;
        relatorio->italico = escolha[2] == 0;
        return 1;
      }
    }
  }
  return 0;
}

/* ============================================ visualizacao e edicao */

typedef struct {
  int colunas;
  int linhas;
  float larguras[MAX_CAMPOS];
  float largura_tabela;
  float altura_titulo;
  float y_tabela;
  float y_total;
  float y_observacoes;
  float altura_documento;
} Layout;

typedef struct {
  Relatorio *relatorio;
  int linha;  /* celula selecionada */
  int coluna;
  float rolagem_x;
  float rolagem_y;
  int ultima_acao;
  char aviso[200];
  double aviso_ate;
} Visualizacao;

/* Calcula largura de cada coluna e a posicao de cada bloco do documento.
   Tudo e medido a partir das listas, entao qualquer edicao ja aparece. */
static void calcular_layout(const Relatorio *r, Layout *layout) {
  float tam_titulo = TAMANHOS_TITULO[r->tamanho_titulo];
  layout->colunas = 0;
  layout->linhas = relatorio_quantidade_linhas(r);
  layout->largura_tabela = 0;

  for (const Coluna *c = r->colunas; c != NULL; c = c->prox) {
    float largura = medir_texto(c->nome, TAM_TEXTO, 1, r->italico);
    for (const Linha *l = r->linhas; l != NULL; l = l->prox)
      largura = fmaxf(largura, medir_texto(linha_valor(l, c->campo), TAM_TEXTO,
                                           r->negrito, r->italico));
    largura = fmaxf(ceilf(largura) + 2 * MARGEM_CELULA, 64);
    layout->larguras[layout->colunas++] = largura;
    layout->largura_tabela += largura;
  }

  /* O documento tem a largura da maior parte: tabela, titulo ou observacao */
  float largura = fmaxf(layout->largura_tabela, 560);
  largura = fmaxf(largura, medir_texto(r->titulo, tam_titulo, r->negrito,
                                       r->italico) + 48);
  for (const Observacao *o = r->observacoes; o != NULL; o = o->prox)
    largura = fmaxf(largura, medir_texto(o->texto, TAM_TEXTO, r->negrito,
                                         r->italico) + 64);
  /* Tabela mais estreita que o documento: distribui a sobra nas colunas */
  if (layout->colunas > 0 && layout->largura_tabela < largura) {
    float sobra = (largura - layout->largura_tabela) / layout->colunas;
    for (int i = 0; i < layout->colunas; i++)
      layout->larguras[i] += sobra;
  }
  layout->largura_tabela = largura;

  layout->altura_titulo = tam_titulo + 58;
  layout->y_tabela = layout->altura_titulo + 18;
  float altura_tabela =
      ALTURA_CABECALHO + fmaxf((float)layout->linhas, 1) * ALTURA_LINHA;
  if (layout->colunas == 0)
    altura_tabela = 56;
  layout->y_total = layout->y_tabela + altura_tabela + 18;
  layout->y_observacoes = layout->y_total + 42 + 18;
  int observacoes = relatorio_quantidade_observacoes(r);
  layout->altura_documento =
      observacoes > 0 ? layout->y_observacoes + 48 + observacoes * 28
                      : layout->y_total + 42;
}

static Rectangle area_visivel(void) {
  return (Rectangle){0, ALTURA_TOPO, (float)GetScreenWidth(),
                     (float)GetScreenHeight() - ALTURA_TOPO - ALTURA_RODAPE};
}

static void avisar(Visualizacao *v, const char *formato, ...) {
  va_list argumentos;
  va_start(argumentos, formato);
  vsnprintf(v->aviso, sizeof(v->aviso), formato, argumentos);
  va_end(argumentos);
  v->aviso_ate = GetTime() + 3.5;
}

static void desenhar_tabela(const Visualizacao *v, const Layout *layout,
                            float ox, float oy) {
  const Relatorio *r = v->relatorio;
  float y = oy + layout->y_tabela;
  float largura = layout->largura_tabela;

  if (layout->colunas == 0) {
    Rectangle vazio = {ox, y, largura, 56};
    desenhar_retangulo(vazio, 2, COR_BORDA, COR_PAPEL);
    desenhar_texto_alinhado("Nenhuma coluna no relatório. Enter > Incluir "
                            "coluna para trazer um campo de volta.",
                            vazio, 1, 0, TAM_TEXTO, 0, 1, COR_SUAVE);
    return;
  }

  /* Cabecalho */
  float x = ox;
  int c = 0;
  for (const Coluna *col = r->colunas; col != NULL; col = col->prox, c++) {
    Rectangle celula = {x, y, layout->larguras[c], ALTURA_CABECALHO};
    int selecionada = c == v->coluna;
    DrawRectangleRec(celula, selecionada ? COR_CLARA : COR_PRIMARIA);
    desenhar_texto_alinhado(col->nome, celula, (int)col->alinhamento,
                            MARGEM_CELULA, TAM_TEXTO, 1, r->italico,
                            selecionada ? COR_PRIMARIA : COR_CLARA);
    x += layout->larguras[c];
  }

  /* Linhas: zebra, linha selecionada realcada, celula selecionada invertida */
  float y_linha = y + ALTURA_CABECALHO;
  int l = 0;
  for (const Linha *linha = r->linhas; linha != NULL;
       linha = linha->prox, l++, y_linha += ALTURA_LINHA) {
    Color fundo = l == v->linha ? COR_REALCE
                                : (l % 2 == 1 ? COR_ZEBRA : COR_PAPEL);
    DrawRectangleRec((Rectangle){ox, y_linha, largura, ALTURA_LINHA}, fundo);
    x = ox;
    c = 0;
    for (const Coluna *col = r->colunas; col != NULL; col = col->prox, c++) {
      Rectangle celula = {x, y_linha, layout->larguras[c], ALTURA_LINHA};
      int selecionada = l == v->linha && c == v->coluna;
      if (selecionada)
        DrawRectangleRec(celula, COR_PRIMARIA);
      desenhar_texto_alinhado(linha_valor(linha, col->campo), celula,
                              (int)col->alinhamento, MARGEM_CELULA, TAM_TEXTO,
                              r->negrito, r->italico,
                              selecionada ? COR_CLARA : COR_TINTA);
      x += layout->larguras[c];
    }
  }
  if (layout->linhas == 0) {
    Rectangle vazio = {ox, y_linha, largura, ALTURA_LINHA};
    DrawRectangleRec(vazio, COR_PAPEL);
    desenhar_texto_alinhado("Nenhum registro encontrado", vazio, 1, 0,
                            TAM_TEXTO, 0, 1, COR_SUAVE);
    y_linha += ALTURA_LINHA;
  }

  /* Grade: linhas horizontais e verticais, depois a borda externa */
  for (float yg = y + ALTURA_CABECALHO + ALTURA_LINHA; yg < y_linha;
       yg += ALTURA_LINHA)
    DrawLineEx((Vector2){ox, yg}, (Vector2){ox + largura, yg}, 1, COR_BORDA);
  x = ox;
  for (int i = 0; i < layout->colunas - 1; i++) {
    x += layout->larguras[i];
    DrawLineEx((Vector2){x, y}, (Vector2){x, y_linha}, 1, COR_BORDA);
  }
  DrawLineEx((Vector2){ox, y + ALTURA_CABECALHO},
             (Vector2){ox + largura, y + ALTURA_CABECALHO}, 2, COR_PRIMARIA);
  DrawRectangleLinesEx((Rectangle){ox, y, largura, y_linha - y}, 2,
                       COR_PRIMARIA);
}

static void desenhar_barras_rolagem(const Visualizacao *v,
                                    const Layout *layout) {
  Rectangle vista = area_visivel();
  float doc_l = layout->largura_tabela + 2 * MARGEM_DOCUMENTO;
  float doc_a = layout->altura_documento + 2 * MARGEM_DOCUMENTO;
  if (doc_a > vista.height) {
    float altura = vista.height * vista.height / doc_a;
    float y = vista.y + (vista.height - altura) * v->rolagem_y /
                            (doc_a - vista.height);
    DrawRectangleRec((Rectangle){vista.width - 8, y, 6, altura},
                     Fade(COR_TINTA, 0.35f));
  }
  if (doc_l > vista.width) {
    float largura = vista.width * vista.width / doc_l;
    float x = (vista.width - largura) * v->rolagem_x / (doc_l - vista.width);
    DrawRectangleRec(
        (Rectangle){x, vista.y + vista.height - 8, largura, 6},
        Fade(COR_TINTA, 0.35f));
  }
}

/* Desenha a tela inteira do relatorio. Tambem serve de fundo para os menus
   e dialogos abertos por cima dela. */
static void desenhar_visualizacao(void *contexto) {
  Visualizacao *v = contexto;
  const Relatorio *r = v->relatorio;
  Layout layout;
  calcular_layout(r, &layout);
  Rectangle vista = area_visivel();
  float tam_titulo = TAMANHOS_TITULO[r->tamanho_titulo];
  float ox = MARGEM_DOCUMENTO - v->rolagem_x;
  float oy = vista.y + MARGEM_DOCUMENTO - v->rolagem_y;
  char texto[160];

  ClearBackground(COR_FUNDO);
  BeginScissorMode((int)vista.x, (int)vista.y, (int)vista.width,
                   (int)vista.height);

  /* Titulo */
  Rectangle caixa = {ox, oy, layout.largura_tabela, layout.altura_titulo};
  desenhar_retangulo(caixa, 2, COR_PRIMARIA, COR_PAPEL);
  DrawRectangleRec((Rectangle){ox, oy, 8, caixa.height}, COR_PRIMARIA);
  desenhar_texto(r->titulo, ox + 26, oy + 14, tam_titulo, r->negrito,
                 r->italico, COR_PRIMARIA);
  snprintf(texto, sizeof(texto), "Gerado em %s", r->gerado_em);
  desenhar_texto(texto, ox + 26, oy + 24 + tam_titulo, 15, 0, r->italico,
                 COR_SUAVE);

  desenhar_tabela(v, &layout, ox, oy);

  /* Total de registros */
  Rectangle total = {ox, oy + layout.y_total, layout.largura_tabela, 42};
  desenhar_retangulo(total, 2, COR_PRIMARIA, COR_PAPEL);
  snprintf(texto, sizeof(texto), "Total de registros: %d", layout.linhas);
  desenhar_texto_alinhado(texto, total, 0, 18, TAM_TEXTO, r->negrito,
                          r->italico, COR_TINTA);

  /* Observacoes */
  if (r->observacoes != NULL) {
    Rectangle caixa_obs = {ox, oy + layout.y_observacoes,
                           layout.largura_tabela,
                           layout.altura_documento - layout.y_observacoes};
    desenhar_retangulo(caixa_obs, 2, COR_PRIMARIA, COR_PAPEL);
    desenhar_texto("Observações", caixa_obs.x + 18, caixa_obs.y + 12, TAM_TEXTO,
                   1, r->italico, COR_PRIMARIA);
    float y = caixa_obs.y + 44;
    for (const Observacao *o = r->observacoes; o != NULL; o = o->prox) {
      DrawCircleV((Vector2){caixa_obs.x + 26, y + 10}, 3, COR_PRIMARIA);
      desenhar_texto(o->texto, caixa_obs.x + 40, y, TAM_TEXTO, r->negrito,
                     r->italico, COR_TINTA);
      y += 28;
    }
  }
  EndScissorMode();

  desenhar_barras_rolagem(v, &layout);
  desenhar_moldura_tela(NULL, "Setas: mover entre células  ·  Enter: menu de "
                              "edição  ·  S: salvar TXT  ·  Esc: voltar ao menu");
  if (layout.linhas > 0 && layout.colunas > 0)
    snprintf(texto, sizeof(texto), "Linha %d de %d  ·  Coluna %d de %d",
             v->linha + 1, layout.linhas, v->coluna + 1, layout.colunas);
  else
    snprintf(texto, sizeof(texto), "%d linhas  ·  %d colunas", layout.linhas,
             layout.colunas);
  desenhar_texto_alinhado(texto, (Rectangle){0, 0, vista.width, ALTURA_TOPO}, 2,
                          24, 18, 0, 0, COR_TINTA);

  if (GetTime() < v->aviso_ate) {
    float largura = medir_texto(v->aviso, 18, 1, 0) + 48;
    Rectangle balao = {(vista.width - largura) / 2,
                       vista.y + vista.height - 64, largura, 44};
    desenhar_retangulo(balao, 2, COR_PRIMARIA, COR_BARRA);
    desenhar_texto_alinhado(v->aviso, balao, 1, 0, 18, 1, 0, COR_CLARA);
  }
}

/* Rola a tela para a celula selecionada ficar visivel. Na primeira linha
   mostra tambem o titulo; na ultima, o total e as observacoes. */
static void mostrar_selecao(Visualizacao *v, const Layout *layout) {
  Rectangle vista = area_visivel();
  float visivel_l = vista.width - 2 * MARGEM_DOCUMENTO;
  float visivel_a = vista.height - 2 * MARGEM_DOCUMENTO;

  float x0 = 0;
  for (int i = 0; i < v->coluna && i < layout->colunas; i++)
    x0 += layout->larguras[i];
  float x1 = x0 + (layout->colunas > 0 ? layout->larguras[v->coluna] : 0);
  float y0 = layout->y_tabela + ALTURA_CABECALHO + v->linha * ALTURA_LINHA;
  float y1 = y0 + ALTURA_LINHA;
  if (v->linha == 0)
    y0 = 0;
  if (v->linha >= layout->linhas - 1)
    y1 = layout->altura_documento;

  if (x1 > v->rolagem_x + visivel_l)
    v->rolagem_x = x1 - visivel_l;
  if (x0 < v->rolagem_x)
    v->rolagem_x = x0;
  if (y1 > v->rolagem_y + visivel_a)
    v->rolagem_y = y1 - visivel_a;
  if (y0 < v->rolagem_y)
    v->rolagem_y = y0;
}

static void limitar_rolagem(Visualizacao *v, const Layout *layout) {
  Rectangle vista = area_visivel();
  float max_x = layout->largura_tabela + 2 * MARGEM_DOCUMENTO - vista.width;
  float max_y = layout->altura_documento + 2 * MARGEM_DOCUMENTO - vista.height;
  v->rolagem_x = fmaxf(0, fminf(v->rolagem_x, fmaxf(0, max_x)));
  v->rolagem_y = fmaxf(0, fminf(v->rolagem_y, fmaxf(0, max_y)));
}

static void ajustar_selecao(Visualizacao *v) {
  int linhas = relatorio_quantidade_linhas(v->relatorio);
  int colunas = relatorio_quantidade_colunas(v->relatorio);
  if (v->linha > linhas - 1)
    v->linha = linhas - 1;
  if (v->coluna > colunas - 1)
    v->coluna = colunas - 1;
  if (v->linha < 0)
    v->linha = 0;
  if (v->coluna < 0)
    v->coluna = 0;
}

static void salvar(Visualizacao *v) {
  if (!DirectoryExists("output"))
    MakeDirectory("output");
  if (salvar_txt(v->relatorio))
    avisar(v, "Relatório salvo em %s", v->relatorio->caminho_txt);
  else
    avisar(v, "Erro ao gravar %s", v->relatorio->caminho_txt);
}

/* Copia um texto cortando em "limite" caracteres (sem partir um acento) */
static void resumir(const char *texto, char *destino, size_t tamanho,
                    int limite) {
  if (largura_utf8(texto) <= limite) {
    snprintf(destino, tamanho, "%s", texto);
    return;
  }
  size_t i = 0;
  int caracteres = 0;
  while (texto[i] != '\0' && i + 8 < tamanho) {
    if (((unsigned char)texto[i] & 0xC0) != 0x80 && caracteres++ == limite)
      break;
    destino[i] = texto[i];
    i++;
  }
  snprintf(destino + i, tamanho - i, "...");
}

enum {
  ACAO_EDITAR_CELULA,
  ACAO_RENOMEAR_COLUNA,
  ACAO_ALINHAMENTO,
  ACAO_MOVER_ESQUERDA,
  ACAO_MOVER_DIREITA,
  ACAO_REMOVER_COLUNA,
  ACAO_INCLUIR_COLUNA,
  ACAO_INSERIR_LINHA,
  ACAO_REMOVER_LINHA,
  ACAO_EDITAR_TITULO,
  ACAO_ADICIONAR_OBSERVACAO,
  ACAO_REMOVER_OBSERVACAO,
  ACAO_FORMATACAO,
  ACAO_SALVAR,
  ACAO_VOLTAR,
  QUANTIDADE_ACOES
};

static const char *const OPCOES_EDICAO[QUANTIDADE_ACOES] = {
    "Editar valor da célula",
    "Renomear coluna",
    "Alinhamento da coluna",
    "Mover coluna para a esquerda",
    "Mover coluna para a direita",
    "Remover coluna",
    "Incluir coluna",
    "Inserir linha abaixo",
    "Remover linha",
    "Editar título",
    "Adicionar observação",
    "Remover observação",
    "Formatação (título, negrito, itálico)",
    "Salvar relatório em TXT",
    "Voltar ao menu principal"};

/* Abre o menu de edicao e executa a opcao escolhida. Devolve 0 quando o
   usuario pede para voltar ao menu principal. */
static int menu_edicao(Visualizacao *v) {
  Relatorio *r = v->relatorio;
  int acao = menu_popup("Editar relatório", OPCOES_EDICAO, QUANTIDADE_ACOES,
                        v->ultima_acao, desenhar_visualizacao, v);
  if (acao < 0)
    return 1;
  v->ultima_acao = acao;

  Coluna *coluna = relatorio_coluna(r, v->coluna);
  Linha *linha = relatorio_linha(r, v->linha);
  char texto[256], pergunta[200];

  switch (acao) {
  case ACAO_EDITAR_CELULA:
    if (coluna == NULL || linha == NULL) {
      avisar(v, "Não há célula selecionada.");
      break;
    }
    snprintf(texto, sizeof(texto), "%s", linha_valor(linha, coluna->campo));
    snprintf(pergunta, sizeof(pergunta), "Novo valor para \"%s\":",
             coluna->nome);
    if (dialogo_texto(pergunta, texto, sizeof(texto), desenhar_visualizacao,
                      v) &&
        !linha_alterar_valor(linha, coluna->campo, texto))
      avisar(v, "Memória insuficiente.");
    break;

  case ACAO_RENOMEAR_COLUNA:
    if (coluna == NULL) {
      avisar(v, "Não há coluna selecionada.");
      break;
    }
    snprintf(texto, sizeof(texto), "%s", coluna->nome);
    if (dialogo_texto("Novo nome da coluna:", texto, sizeof(texto),
                      desenhar_visualizacao, v) &&
        !texto_substituir(&coluna->nome, texto))
      avisar(v, "Memória insuficiente.");
    break;

  case ACAO_ALINHAMENTO:
    if (coluna == NULL) {
      avisar(v, "Não há coluna selecionada.");
      break;
    }
    {
      int escolha = menu_popup("Alinhar a coluna", OPCOES_ALINHAMENTO, 3,
                               (int)coluna->alinhamento, desenhar_visualizacao,
                               v);
      if (escolha >= 0)
        coluna->alinhamento = (Alinhamento)escolha;
    }
    break;

  case ACAO_MOVER_ESQUERDA:
  case ACAO_MOVER_DIREITA:
    v->coluna = relatorio_mover_coluna(
        r, v->coluna, acao == ACAO_MOVER_ESQUERDA ? -1 : 1);
    break;

  case ACAO_REMOVER_COLUNA:
    if (!relatorio_remover_coluna(r, v->coluna))
      avisar(v, "Não há coluna selecionada.");
    break;

  case ACAO_INCLUIR_COLUNA: {
    const char *nomes[MAX_CAMPOS];
    int campos[MAX_CAMPOS], ocultos = 0;
    for (int i = 0; i < r->quantidade_campos; i++) {
      if (!relatorio_campo_visivel(r, i)) {
        nomes[ocultos] = r->campos[i];
        campos[ocultos++] = i;
      }
    }
    if (ocultos == 0) {
      avisar(v, "Todos os campos já estão no relatório.");
      break;
    }
    int escolha = menu_popup("Incluir qual campo?", nomes, ocultos, 0,
                             desenhar_visualizacao, v);
    if (escolha < 0)
      break;
    int posicao = coluna != NULL ? v->coluna + 1 : 0;
    if (relatorio_incluir_coluna(r, campos[escolha], posicao) != NULL)
      v->coluna = posicao;
    else
      avisar(v, "Memória insuficiente.");
    break;
  }

  case ACAO_INSERIR_LINHA: {
    int posicao = linha != NULL ? v->linha + 1 : 0;
    if (relatorio_inserir_linha(r, posicao, NULL) != NULL) {
      v->linha = posicao;
      avisar(v, "Linha em branco inserida: use Editar valor da célula.");
    } else {
      avisar(v, "Memória insuficiente.");
    }
    break;
  }

  case ACAO_REMOVER_LINHA:
    if (!relatorio_remover_linha(r, v->linha))
      avisar(v, "Não há linha selecionada.");
    break;

  case ACAO_EDITAR_TITULO:
    snprintf(texto, sizeof(texto), "%s", r->titulo);
    if (dialogo_texto("Novo título do relatório:", texto, sizeof(texto),
                      desenhar_visualizacao, v) &&
        !texto_substituir(&r->titulo, texto))
      avisar(v, "Memória insuficiente.");
    break;

  case ACAO_ADICIONAR_OBSERVACAO:
    texto[0] = '\0';
    if (dialogo_texto("Texto da observação:", texto, sizeof(texto),
                      desenhar_visualizacao, v) &&
        texto[0] != '\0' && !relatorio_adicionar_observacao(r, texto))
      avisar(v, "Memória insuficiente.");
    break;

  case ACAO_REMOVER_OBSERVACAO: {
    int quantidade = relatorio_quantidade_observacoes(r);
    if (quantidade == 0) {
      avisar(v, "O relatório não tem observações.");
      break;
    }
    char resumos[quantidade][72];
    const char *opcoes[quantidade];
    int i = 0;
    for (const Observacao *o = r->observacoes; o != NULL; o = o->prox, i++) {
      resumir(o->texto, resumos[i], sizeof(resumos[i]), 50);
      opcoes[i] = resumos[i];
    }
    int escolha = menu_popup("Remover qual observação?", opcoes, quantidade, 0,
                             desenhar_visualizacao, v);
    if (escolha >= 0)
      relatorio_remover_observacao(r, escolha);
    break;
  }

  case ACAO_FORMATACAO:
    tela_formatacao(r, "Aplicar", "Formatação");
    break;

  case ACAO_SALVAR:
    salvar(v);
    break;

  case ACAO_VOLTAR:
    return 0;
  }
  ajustar_selecao(v);
  return 1;
}

static void tela_relatorio(Relatorio *relatorio) {
  Visualizacao v;
  memset(&v, 0, sizeof(v));
  v.relatorio = relatorio;
  Layout layout;

  while (!janela_fechada()) {
    BeginDrawing();
    desenhar_visualizacao(&v);
    EndDrawing();

    calcular_layout(relatorio, &layout);
    int mudou = 0;
    if (tecla(KEY_UP) && v.linha > 0)
      v.linha--, mudou = 1;
    if (tecla(KEY_DOWN) && v.linha < layout.linhas - 1)
      v.linha++, mudou = 1;
    if (tecla(KEY_LEFT) && v.coluna > 0)
      v.coluna--, mudou = 1;
    if (tecla(KEY_RIGHT) && v.coluna < layout.colunas - 1)
      v.coluna++, mudou = 1;
    v.rolagem_y -= GetMouseWheelMove() * 48;

    if (IsKeyPressed(KEY_S))
      salvar(&v);
    if (IsKeyPressed(KEY_ESCAPE))
      return;
    if (tecla_enter()) {
      if (!menu_edicao(&v))
        return;
      calcular_layout(relatorio, &layout);
      mudou = 1;
    }
    if (mudou)
      mostrar_selecao(&v, &layout);
    limitar_rolagem(&v, &layout);
  }
}

/* ===================================================== relatorios salvos */

/* Mostra um TXT de output/ em fonte de largura fixa, para as bordas +---+
   ficarem alinhadas como no arquivo. Somente leitura. */
static void tela_arquivo(const char *caminho) {
  char *conteudo = LoadFileText(caminho);
  if (conteudo == NULL) {
    dialogo_mensagem("Não foi possível abrir o arquivo.", NULL, NULL);
    return;
  }

  /* Separa as linhas no proprio texto: cada '\n' vira fim de string e o
     vetor guarda onde cada linha comeca. */
  int quantidade = 1;
  for (const char *p = conteudo; *p != '\0'; p++)
    if (*p == '\n')
      quantidade++;
  char **linhas = alocar(sizeof(char *) * (size_t)quantidade);
  if (linhas == NULL) {
    UnloadFileText(conteudo);
    return;
  }
  int n = 0, mais_larga = 0;
  char *inicio = conteudo;
  for (char *p = conteudo;; p++) {
    if (*p != '\n' && *p != '\0')
      continue;
    int fim_do_texto = *p == '\0';
    *p = '\0';
    if (p > inicio && p[-1] == '\r')
      p[-1] = '\0';
    linhas[n++] = inicio;
    if (largura_utf8(inicio) > mais_larga)
      mais_larga = largura_utf8(inicio);
    if (fim_do_texto)
      break;
    inicio = p + 1;
  }
  if (n > 1 && linhas[n - 1][0] == '\0')
    n--;

  const float tamanho = 18, altura_linha = 24;
  float largura_letra = largura_caractere_mono(tamanho);
  int primeira = 0;
  float rolagem_x = 0;
  char info[96];

  while (!janela_fechada()) {
    Rectangle vista = area_visivel();
    Rectangle folha = {vista.x + 24, vista.y + 20, vista.width - 48,
                       vista.height - 40};
    int cabem = (int)((folha.height - 24) / altura_linha);
    if (cabem < 1)
      cabem = 1;

    BeginDrawing();
    ClearBackground(COR_FUNDO);
    desenhar_retangulo(folha, 2, COR_BORDA, COR_PAPEL);
    BeginScissorMode((int)folha.x + 2, (int)folha.y + 2, (int)folha.width - 4,
                     (int)folha.height - 4);
    for (int i = 0; i < cabem && primeira + i < n; i++) {
      const char *linha = linhas[primeira + i];
      desenhar_texto_mono(linha, folha.x + 16 - rolagem_x,
                          folha.y + 12 + i * altura_linha, tamanho,
                          linha[0] == '+' ? COR_PRIMARIA : COR_TINTA);
    }
    EndScissorMode();
    desenhar_moldura_tela(GetFileName(caminho),
                          "Setas: rolar  ·  PgUp/PgDn: página  ·  Home/End: "
                          "início/fim  ·  Esc ou Enter: voltar");
    int ultima = primeira + cabem < n ? primeira + cabem : n;
    snprintf(info, sizeof(info), "Linhas %d a %d de %d", primeira + 1, ultima,
             n);
    desenhar_texto_alinhado(
        info,
        (Rectangle){0, vista.y + vista.height, vista.width, ALTURA_RODAPE}, 2,
        24, 16, 0, 0, COR_SUAVE);
    EndDrawing();

    if (tecla(KEY_DOWN))
      primeira++;
    if (tecla(KEY_UP))
      primeira--;
    if (tecla(KEY_PAGE_DOWN))
      primeira += cabem;
    if (tecla(KEY_PAGE_UP))
      primeira -= cabem;
    if (IsKeyPressed(KEY_HOME))
      primeira = 0;
    if (IsKeyPressed(KEY_END))
      primeira = n;
    primeira -= (int)(GetMouseWheelMove() * 3);
    int maxima = n - cabem > 0 ? n - cabem : 0;
    primeira = primeira < 0 ? 0 : (primeira > maxima ? maxima : primeira);

    float max_x = fmaxf(0, mais_larga * largura_letra + 32 - folha.width);
    if (tecla(KEY_RIGHT))
      rolagem_x += largura_letra * 4;
    if (tecla(KEY_LEFT))
      rolagem_x -= largura_letra * 4;
    rolagem_x = fmaxf(0, fminf(rolagem_x, max_x));

    if (IsKeyPressed(KEY_ESCAPE) || tecla_enter())
      break;
  }
  free(linhas);
  UnloadFileText(conteudo);
}

/* Lista os arquivos como botoes, com a data em que foram salvos.
   Devolve o indice escolhido ou -1 (Esc). */
static int escolher_arquivo(const FilePathList *arquivos, int *ativo) {
  const int n = (int)arquivos->count;
  const float largura = 720, altura_opcao = 40, espaco = 7;
  char datas[n][32];
  int primeira = 0;

  for (int i = 0; i < n; i++) {
    time_t momento = (time_t)GetFileModTime(arquivos->paths[i]);
    struct tm *data = localtime(&momento);
    datas[i][0] = '\0';
    if (data != NULL)
      strftime(datas[i], sizeof(datas[i]), "salvo em %d/%m/%Y %H:%M", data);
  }
  if (*ativo >= n)
    *ativo = n - 1;

  while (!janela_fechada()) {
    float w = (float)GetScreenWidth(), h = (float)GetScreenHeight();
    float x = (w - largura) / 2, y0 = ALTURA_TOPO + 100;
    int cabem = (int)((h - y0 - ALTURA_RODAPE - 40) / (altura_opcao + espaco));
    if (cabem < 1)
      cabem = 1;
    if (*ativo < primeira)
      primeira = *ativo;
    if (*ativo >= primeira + cabem)
      primeira = *ativo - cabem + 1;

    BeginDrawing();
    ClearBackground(COR_FUNDO);
    desenhar_moldura_tela("Relatórios salvos",
                          "Setas: escolher o arquivo  ·  Enter: abrir  ·  "
                          "Esc: voltar ao menu");
    desenhar_texto_alinhado("Relatórios salvos na pasta output",
                            (Rectangle){0, ALTURA_TOPO + 30, w, 30}, 1, 0, 24,
                            1, 0, COR_TINTA);
    for (int i = primeira; i < n && i < primeira + cabem; i++) {
      Botao opcao =
          criar_botao(x, y0 + (i - primeira) * (altura_opcao + espaco),
                      largura, altura_opcao, GetFileName(arquivos->paths[i]));
      opcao.alinhamento = 0;
      opcao.tamanho_fonte = 18;
      desenhar_botao(&opcao, i == *ativo);
      desenhar_texto_alinhado(datas[i], opcao.area, 2, 18, 15, 0, 0,
                              i == *ativo ? COR_PAPEL : COR_SUAVE);
    }
    if (primeira > 0)
      desenhar_texto_alinhado("mais acima", (Rectangle){0, y0 - 26, w, 20}, 1,
                              0, 14, 0, 0, COR_SUAVE);
    if (primeira + cabem < n)
      desenhar_texto_alinhado(
          "mais abaixo",
          (Rectangle){0, y0 + cabem * (altura_opcao + espaco), w, 20}, 1, 0,
          14, 0, 0, COR_SUAVE);
    EndDrawing();

    if (tecla(KEY_UP))
      *ativo = (*ativo + n - 1) % n;
    if (tecla(KEY_DOWN))
      *ativo = (*ativo + 1) % n;
    if (tecla_enter())
      return *ativo;
    if (IsKeyPressed(KEY_ESCAPE))
      return -1;
  }
  return -1;
}

static int comparar_caminhos(const void *a, const void *b) {
  return strcmp(*(char *const *)a, *(char *const *)b);
}

static void tela_salvos(void) {
  int ativo = 0;
  while (!janela_fechada()) {
    /* Relido a cada volta: um relatorio salvo agora ja aparece na lista */
    FilePathList arquivos = {0};
    if (DirectoryExists("output"))
      arquivos = LoadDirectoryFilesEx("output", ".txt", false);
    if (arquivos.count == 0) {
      UnloadDirectoryFiles(arquivos);
      dialogo_mensagem("Nenhum relatório salvo na pasta output.", NULL, NULL);
      return;
    }
    qsort(arquivos.paths, arquivos.count, sizeof(char *), comparar_caminhos);

    int escolha = escolher_arquivo(&arquivos, &ativo);
    if (escolha >= 0)
      tela_arquivo(arquivos.paths[escolha]);
    UnloadDirectoryFiles(arquivos);
    if (escolha < 0)
      return;
  }
}

/* ================================================================ fluxo */

void interface_iniciar(void) {
  grafico_iniciar(1280, 720, "Gerador de Relatórios - Streaming");
}

void interface_encerrar(void) { grafico_encerrar(); }

void interface_executar(const Dados *dados) {
  int escolha = 0;
  while (!janela_fechada()) {
    escolha = tela_menu_principal(escolha);
    if (escolha < 0 || escolha == OPCAO_SAIR)
      return;
    if (escolha == OPCAO_SALVOS) {
      tela_salvos();
      continue;
    }

    Relatorio *relatorio = montar_relatorio(escolha, dados);
    if (relatorio == NULL) {
      dialogo_mensagem("Memória insuficiente para montar o relatório.", NULL,
                       NULL);
      continue;
    }

    /* Campos -> formatacao -> relatorio na tela. "Voltar" na formatacao
       retorna para a escolha de campos. */
    int etapa = 0;
    while (etapa >= 0 && !janela_fechada()) {
      if (etapa == 0)
        etapa = tela_campos(relatorio) ? 1 : -1;
      else if (etapa == 1)
        etapa = tela_formatacao(relatorio, "Gerar relatório",
                                "Passo 2 de 2: formatação")
                    ? 2
                    : 0;
      else {
        tela_relatorio(relatorio);
        etapa = -1;
      }
    }
    relatorio_liberar(relatorio);
  }
}
