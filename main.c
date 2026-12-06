#include "interface.h"
#include "leitura.h"
#include "relatorio.h"

int main(void) {
  /* Abre a janela antes de ler: se o programa foi aberto com dois cliques,
     interface_iniciar muda para a pasta do executavel, onde esta input/. */
  interface_iniciar();

  Dados dados;
  dados.usuarios = ler_usuarios("input/usuarios.txt");
  dados.assinaturas = ler_assinaturas("input/assinaturas.txt");
  dados.midias = ler_midias("input/midias.txt");
  dados.filmes = ler_filmes("input/filmes.txt");
  dados.series = ler_series("input/series.txt");
  dados.consumidas = ler_midias_consumidas("input/midias_consumidas.txt");

  interface_executar(&dados);

  liberar_usuarios(dados.usuarios);
  liberar_assinaturas(dados.assinaturas);
  liberar_midias(dados.midias);
  liberar_filmes(dados.filmes);
  liberar_series(dados.series);
  liberar_midias_consumidas(dados.consumidas);
  interface_encerrar();
  return 0;
}
