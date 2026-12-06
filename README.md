# Gerador de relatórios - streaming (fase 2: interface gráfica)

**Equipe:** Vinícius Miranda, Guilherme Davi, João Carvalho, Mário Maux e Nayson Honorato

**Biblioteca gráfica:** [Raylib](https://www.raylib.com) 5.5 (licença zlib), já incluída em `lib/raylib/`
para Windows 64 bits.

Lê 6 arquivos de texto (`input/`), monta listas encadeadas e mostra os relatórios **na tela**, desenhados
com retângulos e linhas. O relatório gerado fica guardado em listas dinâmicas, então dá para editá-lo
na própria tela e salvar em TXT (`output/`) sem rodar o programa de novo.

## Compilar e rodar

**Windows** (precisa de GCC **64 bits**: WinLibs, w64devkit ou MSYS2 UCRT64; o MinGW 32 bits antigo não
serve, porque a Raylib incluída é de 64 bits):

```
compilar.bat
gerador.exe
```

Se o `gcc` do PATH for o de 32 bits, o `compilar.bat` avisa. Aponte para o de 64 bits e rode de novo:
`set GCC=C:\caminho\mingw64\bin\gcc.exe`.

**Linux** (Debian/Ubuntu: `sudo apt install libraylib-dev`):

```
gcc -Wall -Wextra main.c leitura.c modelo.c relatorio.c saida_txt.c grafico.c interface.c -lraylib -lGL -lm -lpthread -ldl -lrt -lX11 -o gerador
./gerador
```

Rode de dentro desta pasta (no Windows também funciona com dois cliques no `gerador.exe`).

## Como usar

Tudo é feito com as **setas** e **Enter** (Esc volta uma tela).

1. **Menu principal**: escolha um dos 8 relatórios, ou *Relatórios salvos*. A opção ativa (a que o
   Enter abre) aparece com as cores da área e do texto invertidas (vermelho e preto).
2. **Campos**: marque/desmarque os campos com Enter e vá em *Continuar*.
3. **Formatação**: o programa pergunta o tamanho do título (normal, médio ou pequeno), se o texto sai em
   negrito e se sai em itálico. A prévia à direita mostra o resultado.
4. **Relatório na tela**: as setas movem a célula selecionada (a tela rola sozinha). Enter abre o menu de
   edição:
   - editar o valor de uma célula; renomear, alinhar (esquerda/centro/direita), mover, remover ou
     incluir de volta uma coluna;
   - inserir linha em branco ou remover linha;
   - editar o título, adicionar ou remover observações (texto livre no fim do relatório);
   - mudar a formatação de novo;
   - salvar em TXT (atalho: tecla **S**).
5. **Relatórios salvos**: lista os TXT da pasta `output/` com a data em que foram salvos. Enter abre o
   arquivo na tela, em fonte de largura fixa, do jeito que ele está gravado (setas, PgUp/PgDn e
   Home/End para rolar).

As cores ficam em `grafico.h` (tema preto e vermelho).

## Módulos

| Arquivo | O que faz |
|---|---|
| `entidades.h` | uma struct por tabela (usuário, assinatura, mídia, filme, série, mídia consumida) |
| `leitura.c` | lê cada arquivo (campos separados por `;` ou tab) e monta a lista; libera as listas |
| `modelo.c` | **o relatório em listas encadeadas**: colunas, linhas (cada uma com sua lista de células) e observações, com as operações de inserir, remover, mover e alterar |
| `relatorio.c` | junta as listas lidas e monta cada um dos 8 relatórios no modelo |
| `saida_txt.c` | grava o estado atual do relatório em TXT, com bordas e colunas alinhadas |
| `grafico.c` | camada sobre a Raylib: retângulo com cor da linha e da área, texto (negrito/itálico), botão, menu, caixa de digitação |
| `interface.c` | as telas: menu principal, campos, formatação, o relatório com edição e os relatórios salvos |
| `main.c` | abre a janela, lê os arquivos, roda a interface e libera a memória |

### Estrutura de dados do relatório

```
Relatorio
 ├─ colunas:     Coluna → Coluna → ...      (ordem de exibição, nome, alinhamento, campo de origem)
 ├─ linhas:      Linha → Linha → ...
 │                └─ celulas: Celula → Celula → ...   (um valor por campo original)
 └─ observacoes: Observacao → ...
```

Remover uma coluna só tira o nó da lista de colunas: as células continuam nas linhas, por isso o campo
pode ser incluído de volta. Mover uma coluna é desligar o nó e religá-lo em outra posição.

### Fontes

O programa usa a Arial do Windows ou a DejaVu/Liberation do Linux. Para usar outra fonte, coloque
`normal.ttf`, `negrito.ttf`, `italico.ttf` e `negrito_italico.ttf` numa pasta `fonts/`. A tela de
relatórios salvos usa Consolas (Windows) ou DejaVu Sans Mono (Linux), ou `fonts/mono.ttf`. Se faltar o
arquivo de negrito ou de itálico, o estilo é simulado (texto desenhado duas vezes / inclinado).
