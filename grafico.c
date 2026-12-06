#include "grafico.h"
#include "rlgl.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

#define TAMANHO_BASE_FONTE 48
#define INCLINACAO_ITALICO 0.2f

/* ----------------------------------------------------------------- fontes */

/* Familias de fonte procuradas, na ordem: pasta fonts/ do projeto, Arial do
   Windows, DejaVu e Liberation do Linux. Cada uma tem 4 arquivos:
   normal, negrito, italico e negrito+italico. */
static const char *const FAMILIAS[][4] = {
    {"fonts/normal.ttf", "fonts/negrito.ttf", "fonts/italico.ttf",
     "fonts/negrito_italico.ttf"},
    {"C:/Windows/Fonts/arial.ttf", "C:/Windows/Fonts/arialbd.ttf",
     "C:/Windows/Fonts/ariali.ttf", "C:/Windows/Fonts/arialbi.ttf"},
    {"/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
     "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",
     "/usr/share/fonts/truetype/dejavu/DejaVuSans-Oblique.ttf",
     "/usr/share/fonts/truetype/dejavu/DejaVuSans-BoldOblique.ttf"},
    {"/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
     "/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf",
     "/usr/share/fonts/truetype/liberation/LiberationSans-Italic.ttf",
     "/usr/share/fonts/truetype/liberation/LiberationSans-BoldItalic.ttf"},
};

/* Fonte de largura fixa, para os TXT salvos */
static const char *const FONTES_MONO[] = {
    "fonts/mono.ttf", "C:/Windows/Fonts/consola.ttf",
    "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf",
    "/usr/share/fonts/truetype/liberation/LiberationMono-Regular.ttf"};

/* Estilo: bit 0 = negrito, bit 1 = italico */
static Font fontes[4];
static int tem_fonte[4];
static Font fonte_mono;
static int tem_mono = 0;
static int usando_fonte_padrao = 0;
static int fechada = 0;

static Font carregar_fonte(const char *arquivo) {
  /* ASCII (32-126) e Latin-1 (160-255): cobre os acentos do portugues */
  int codigos[191];
  int n = 0;
  for (int c = 32; c <= 126; c++)
    codigos[n++] = c;
  for (int c = 160; c <= 255; c++)
    codigos[n++] = c;

  Font fonte = LoadFontEx(arquivo, TAMANHO_BASE_FONTE, codigos, n);
  GenTextureMipmaps(&fonte.texture);
  SetTextureFilter(fonte.texture, TEXTURE_FILTER_TRILINEAR);
  return fonte;
}

static void carregar_fontes(void) {
  int familias = (int)(sizeof(FAMILIAS) / sizeof(FAMILIAS[0]));
  for (int f = 0; f < familias && !tem_fonte[0]; f++) {
    if (!FileExists(FAMILIAS[f][0]))
      continue;
    for (int e = 0; e < 4; e++) {
      if (FileExists(FAMILIAS[f][e])) {
        fontes[e] = carregar_fonte(FAMILIAS[f][e]);
        tem_fonte[e] = 1;
      }
    }
  }
  if (!tem_fonte[0]) {
    fontes[0] = GetFontDefault();
    usando_fonte_padrao = 1;
  }

  int monos = (int)(sizeof(FONTES_MONO) / sizeof(FONTES_MONO[0]));
  for (int i = 0; i < monos && !tem_mono; i++) {
    if (FileExists(FONTES_MONO[i])) {
      fonte_mono = carregar_fonte(FONTES_MONO[i]);
      tem_mono = 1;
    }
  }
  if (!tem_mono)
    fonte_mono = fontes[0]; /* sem fonte fixa: as bordas podem desalinhar */
}

/* Escolhe a fonte do estilo pedido. O que faltar em arquivo e simulado:
   negrito desenhando duas vezes, italico inclinando o texto. */
static Font escolher_fonte(int negrito, int italico, int *simular_negrito,
                           int *simular_italico) {
  int pedido = (negrito ? 1 : 0) | (italico ? 2 : 0);
  int estilo = 0;
  if (tem_fonte[pedido])
    estilo = pedido;
  else if (pedido == 3 && tem_fonte[1])
    estilo = 1;
  else if (pedido == 3 && tem_fonte[2])
    estilo = 2;
  *simular_negrito = negrito && !(estilo & 1);
  *simular_italico = italico && !(estilo & 2);
  return fontes[estilo];
}

static float espacamento(float tamanho) {
  return usando_fonte_padrao ? tamanho / 10.0f : 0.0f;
}

/* ------------------------------------------------------------------ janela */

void grafico_iniciar(int largura, int altura, const char *titulo) {
  /* Aberto com dois cliques: procura input/ ao lado do executavel */
  if (!DirectoryExists("input"))
    ChangeDirectory(GetApplicationDirectory());

  SetTraceLogLevel(LOG_WARNING);
  SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT |
                 FLAG_VSYNC_HINT);
  InitWindow(largura, altura, titulo);
  SetWindowMinSize(1000, 680);
  SetExitKey(KEY_NULL); /* Esc volta de tela, nao fecha o programa */
  SetTargetFPS(60);
  carregar_fontes();
}

void grafico_encerrar(void) {
  for (int e = 0; e < 4; e++)
    if (tem_fonte[e])
      UnloadFont(fontes[e]);
  if (tem_mono)
    UnloadFont(fonte_mono);
  CloseWindow();
}

int janela_fechada(void) {
  if (WindowShouldClose())
    fechada = 1;
  return fechada;
}

int tecla(int codigo) {
  return IsKeyPressed(codigo) || IsKeyPressedRepeat(codigo);
}

int tecla_enter(void) {
  return IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER);
}

/* ---------------------------------------------------------------- desenho */

void desenhar_retangulo(Rectangle area, float espessura, Color cor_linha,
                        Color cor_area) {
  DrawRectangleRec(area, cor_area);
  if (espessura > 0)
    DrawRectangleLinesEx(area, espessura, cor_linha);
}

static void desenhar_texto_reto(Font fonte, const char *texto, Vector2 posicao,
                                float tamanho, int simular_negrito,
                                Color cor) {
  float espaco = espacamento(tamanho);
  DrawTextEx(fonte, texto, posicao, tamanho, espaco, cor);
  if (simular_negrito) {
    posicao.x += fmaxf(1.0f, tamanho / 22.0f);
    DrawTextEx(fonte, texto, posicao, tamanho, espaco, cor);
  }
}

void desenhar_texto(const char *texto, float x, float y, float tamanho,
                    int negrito, int italico, Color cor) {
  int simular_negrito, simular_italico;
  Font fonte = escolher_fonte(negrito, italico, &simular_negrito,
                              &simular_italico);
  x = floorf(x);
  y = floorf(y);
  if (!simular_italico) {
    desenhar_texto_reto(fonte, texto, (Vector2){x, y}, tamanho,
                        simular_negrito, cor);
    return;
  }

  /* Italico simulado: cisalhamento horizontal em torno da linha de base */
  float base = tamanho * 0.8f;
  float cisalhamento[16] = {1, 0, 0, 0, -INCLINACAO_ITALICO, 1, 0, 0,
                            0, 0, 1, 0, 0,                   0, 0, 1};
  rlPushMatrix();
  rlTranslatef(x, y + base, 0);
  rlMultMatrixf(cisalhamento);
  desenhar_texto_reto(fonte, texto, (Vector2){0, -base}, tamanho,
                      simular_negrito, cor);
  rlPopMatrix();
}

float medir_texto(const char *texto, float tamanho, int negrito,
                  int italico) {
  int simular_negrito, simular_italico;
  Font fonte = escolher_fonte(negrito, italico, &simular_negrito,
                              &simular_italico);
  float largura = MeasureTextEx(fonte, texto, tamanho, espacamento(tamanho)).x;
  if (simular_negrito)
    largura += fmaxf(1.0f, tamanho / 22.0f);
  if (simular_italico)
    largura += INCLINACAO_ITALICO * tamanho * 0.8f;
  return largura;
}

void desenhar_texto_alinhado(const char *texto, Rectangle area,
                             int alinhamento, float margem, float tamanho,
                             int negrito, int italico, Color cor) {
  float largura = medir_texto(texto, tamanho, negrito, italico);
  float x = area.x + margem;
  if (alinhamento == 1)
    x = area.x + (area.width - largura) / 2;
  else if (alinhamento == 2)
    x = area.x + area.width - margem - largura;
  float y = area.y + (area.height - tamanho) / 2;
  desenhar_texto(texto, x, y, tamanho, negrito, italico, cor);
}

void desenhar_texto_mono(const char *texto, float x, float y, float tamanho,
                         Color cor) {
  DrawTextEx(fonte_mono, texto, (Vector2){floorf(x), floorf(y)}, tamanho,
             espacamento(tamanho), cor);
}

float largura_caractere_mono(float tamanho) {
  return MeasureTextEx(fonte_mono, "M", tamanho, espacamento(tamanho)).x +
         espacamento(tamanho);
}

/* Triangulo apontando para a direita (indicador da linha em foco) */
void desenhar_seta(float x, float y, float tamanho, Color cor) {
  DrawTriangle((Vector2){x, y - tamanho / 2}, (Vector2){x, y + tamanho / 2},
               (Vector2){x + tamanho * 0.8f, y}, cor);
}

Botao criar_botao(float x, float y, float largura, float altura,
                  const char *texto) {
  Botao botao;
  botao.area = (Rectangle){x, y, largura, altura};
  botao.espessura = 2;
  botao.cor_linha = COR_PRIMARIA;
  botao.cor_area = COR_PAPEL;
  botao.cor_texto = COR_PRIMARIA;
  botao.tamanho_fonte = 20;
  botao.alinhamento = 1;
  botao.margem = 18;
  botao.texto = texto;
  return botao;
}

/* Opcao ativa: a cor da area e a cor do texto sao invertidas */
void desenhar_botao(const Botao *botao, int ativo) {
  Color area = ativo ? botao->cor_texto : botao->cor_area;
  Color texto = ativo ? botao->cor_area : botao->cor_texto;
  desenhar_retangulo(botao->area, botao->espessura, botao->cor_linha, area);
  desenhar_texto_alinhado(botao->texto, botao->area, botao->alinhamento,
                          botao->margem, botao->tamanho_fonte, 1, 0, texto);
}

void desenhar_painel(Rectangle area, const char *titulo) {
  DrawRectangleRec((Rectangle){area.x + 6, area.y + 6, area.width, area.height},
                   Fade(BLACK, 0.6f));
  desenhar_retangulo(area, 2, COR_PRIMARIA, COR_PAPEL);
  if (titulo != NULL) {
    DrawRectangleRec((Rectangle){area.x, area.y, area.width, 44},
                     COR_PRIMARIA);
    desenhar_texto(titulo, area.x + 18, area.y + 12, 20, 1, 0, COR_CLARA);
  }
}

/* Barra de titulo no alto e barra de teclas no rodape */
void desenhar_moldura_tela(const char *titulo, const char *dicas) {
  float largura = (float)GetScreenWidth();
  float altura = (float)GetScreenHeight();

  DrawRectangleRec((Rectangle){0, 0, largura, ALTURA_TOPO}, COR_BARRA);
  DrawRectangleRec((Rectangle){0, ALTURA_TOPO - 2, largura, 2}, COR_PRIMARIA);
  desenhar_texto("GERADOR DE RELATÓRIOS", 24, 14, 26, 1, 0, COR_PRIMARIA);
  float x = 24 + medir_texto("GERADOR DE RELATÓRIOS", 26, 1, 0) + 14;
  desenhar_texto("streaming", x, 20, 20, 0, 0, COR_SUAVE);
  if (titulo != NULL)
    desenhar_texto_alinhado(titulo, (Rectangle){0, 0, largura, ALTURA_TOPO},
                            2, 24, 19, 0, 0, COR_TINTA);

  Rectangle rodape = {0, altura - ALTURA_RODAPE, largura, ALTURA_RODAPE};
  DrawRectangleRec(rodape, COR_BARRA);
  if (dicas != NULL)
    desenhar_texto_alinhado(dicas, rodape, 0, 24, 16, 0, 0, COR_SUAVE);
}

/* ---------------------------------------------------------------- dialogos */

static void escurecer_fundo(DesenharFundo fundo, void *contexto) {
  ClearBackground(COR_FUNDO);
  if (fundo != NULL)
    fundo(contexto);
  DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, 0.6f));
}

int menu_popup(const char *titulo, const char *const opcoes[], int quantidade,
               int inicial, DesenharFundo fundo, void *contexto) {
  if (quantidade <= 0)
    return -1;
  int ativo = (inicial >= 0 && inicial < quantidade) ? inicial : 0;
  const float altura_opcao = 32, espaco = 5, tamanho = 18;

  float largura = medir_texto(titulo, 20, 1, 0) + 48;
  for (int i = 0; i < quantidade; i++)
    largura = fmaxf(largura, medir_texto(opcoes[i], tamanho, 1, 0) + 72);

  /* Desenha primeiro e le o teclado depois: assim o Enter que abriu o menu
     nao escolhe a primeira opcao sozinho. */
  while (!janela_fechada()) {
    float altura = 44 + 14 + quantidade * (altura_opcao + espaco) + 10;
    Rectangle painel = {(GetScreenWidth() - largura) / 2,
                        (GetScreenHeight() - altura) / 2, largura, altura};
    BeginDrawing();
    escurecer_fundo(fundo, contexto);
    desenhar_painel(painel, titulo);
    for (int i = 0; i < quantidade; i++) {
      Botao opcao = criar_botao(painel.x + 16,
                                painel.y + 58 + i * (altura_opcao + espaco),
                                largura - 32, altura_opcao, opcoes[i]);
      opcao.tamanho_fonte = tamanho;
      opcao.alinhamento = 0;
      opcao.espessura = 1;
      desenhar_botao(&opcao, i == ativo);
    }
    EndDrawing();

    if (tecla(KEY_UP))
      ativo = (ativo + quantidade - 1) % quantidade;
    if (tecla(KEY_DOWN))
      ativo = (ativo + 1) % quantidade;
    if (tecla_enter())
      return ativo;
    if (IsKeyPressed(KEY_ESCAPE))
      return -1;
  }
  return -1;
}

static void apagar_ultimo_caractere(char *texto) {
  size_t tamanho = strlen(texto);
  while (tamanho > 0) {
    tamanho--;
    /* bytes de continuacao UTF-8 comecam com 10xxxxxx */
    if (((unsigned char)texto[tamanho] & 0xC0) != 0x80)
      break;
  }
  texto[tamanho] = '\0';
}

int dialogo_texto(const char *pergunta, char *destino, int capacidade,
                  DesenharFundo fundo, void *contexto) {
  char texto[512];
  int limite = capacidade < (int)sizeof(texto) ? capacidade : (int)sizeof(texto);
  snprintf(texto, (size_t)limite, "%s", destino);
  while (GetCharPressed() != 0)
    ;

  while (!janela_fechada()) {
    float largura = fminf(760, GetScreenWidth() - 80.0f);
    Rectangle painel = {(GetScreenWidth() - largura) / 2,
                        (GetScreenHeight() - 190) / 2.0f, largura, 190};
    Rectangle campo = {painel.x + 20, painel.y + 92, largura - 40, 42};

    BeginDrawing();
    escurecer_fundo(fundo, contexto);
    desenhar_painel(painel, "Digite");
    desenhar_texto(pergunta, painel.x + 20, painel.y + 58, 18, 0, 0, COR_TINTA);
    desenhar_retangulo(campo, 2, COR_PRIMARIA, COR_ZEBRA);

    /* Texto maior que o campo: mostra o final, onde esta o cursor */
    float largura_texto = medir_texto(texto, 20, 0, 0);
    float x = campo.x + 10;
    if (largura_texto > campo.width - 24)
      x = campo.x + campo.width - 14 - largura_texto;
    BeginScissorMode((int)campo.x + 2, (int)campo.y, (int)campo.width - 4,
                     (int)campo.height);
    desenhar_texto(texto, x, campo.y + 11, 20, 0, 0, COR_TINTA);
    if (((int)(GetTime() * 2)) % 2 == 0)
      DrawRectangleRec(
          (Rectangle){x + largura_texto + 2, campo.y + 9, 2, campo.height - 18},
          COR_PRIMARIA);
    EndScissorMode();

    desenhar_texto("Enter confirma  ·  Esc cancela", painel.x + 20,
                   painel.y + 150, 15, 0, 0, COR_SUAVE);
    EndDrawing();

    int codigo;
    while ((codigo = GetCharPressed()) != 0) {
      if ((codigo >= 32 && codigo <= 126) || (codigo >= 160 && codigo <= 255)) {
        int bytes = 0;
        const char *utf8 = CodepointToUTF8(codigo, &bytes);
        size_t usado = strlen(texto);
        if ((int)usado + bytes < limite) {
          memcpy(texto + usado, utf8, (size_t)bytes);
          texto[usado + (size_t)bytes] = '\0';
        }
      }
    }
    if (tecla(KEY_BACKSPACE))
      apagar_ultimo_caractere(texto);
    if (tecla_enter()) {
      snprintf(destino, (size_t)capacidade, "%s", texto);
      return 1;
    }
    if (IsKeyPressed(KEY_ESCAPE))
      return 0;
  }
  return 0;
}

void dialogo_mensagem(const char *mensagem, DesenharFundo fundo,
                      void *contexto) {
  float largura = fmaxf(420, medir_texto(mensagem, 18, 0, 0) + 60);
  while (!janela_fechada()) {
    Rectangle painel = {(GetScreenWidth() - largura) / 2,
                        (GetScreenHeight() - 170) / 2.0f, largura, 170};
    BeginDrawing();
    escurecer_fundo(fundo, contexto);
    desenhar_painel(painel, "Aviso");
    desenhar_texto(mensagem, painel.x + 30, painel.y + 66, 18, 0, 0, COR_TINTA);
    Botao ok = criar_botao(painel.x + (largura - 140) / 2, painel.y + 110, 140,
                           40, "OK");
    desenhar_botao(&ok, 1);
    EndDrawing();
    if (tecla_enter() || IsKeyPressed(KEY_ESCAPE))
      return;
  }
}
