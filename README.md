# Truco em C

Projeto prático de Estruturas de Dados: implementação de um jogo de **Truco Mineiro** em C com suporte a **2 jogadores (1x1)** e **4 jogadores (2x2 em duplas)**, utilizando Tipos Abstratos de Dados (TADs) próprios — **Pilha** em vetor dinâmico e **Lista** duplamente encadeada circular com nó sentinela e iterador.

## Estrutura do projeto

- `include/stack.h` / `src/stack.c` — TAD Pilha genérica com redimensionamento dinâmico.
- `include/list.h` / `src/list.c` — TAD Lista duplamente encadeada circular com sentinela e `ListIter`.
- `include/card.h` / `src/card.c` — Cartas, naipes, manilhas fixas e comparação de força.
- `include/deck.h` / `src/deck.c` — TAD Baralho de 40 cartas usando exclusivamente `Stack`.
- `include/player.h` / `src/player.c` — TAD Jogador (`Player`: mão via `ListIter`, pontuação e utilitários do jogador).
- `include/bot_ai.h` / `src/bot_ai.c` — IA adaptativa do bot (estilos por mão, detecção de blefe, avaliação contextual de mão e decisões de Truco/mão de 11).
- `include/game.h` / `src/game.c` — Motor do jogo (`Game`: vazas, mesa via `List`, histórico via `Stack`, Truco `1→3→6→9→12`, mão de 11 e mão de ferro).
- `include/ui.h` / `src/ui.c` — Interface em terminal e leitura segura de entrada.
- `src/main.c` — Loop principal da partida e menu interativo.
- `tests/` — Testes unitários em C11 (`tests/test_adts.c` e `tests/test_game.c`).
- `Makefile` — Automação de compilação, execução, testes e documentação.
- `docs/` — Documentação técnica ([`docs/README.md`](docs/README.md)) e configuração do Doxygen (`docs/Doxyfile`).

## Compilação e execução

```bash
make          # Compila o executável ./truco (-std=c11 -Wall -Wextra -Wpedantic)
make run      # Compila e executa ./truco
make test     # Executa os testes unitários (test_adts e test_game)
make test-asan # Executa os testes com AddressSanitizer e UndefinedBehaviorSanitizer
make docs     # Gera a documentação HTML em docs/html/index.html
make clean    # Remove build/ e ./truco
```

## Como utilizar / Jogar

### Menu principal
- `[1]` **Mesa de 2 jogadores (1x1 vs Bot)**
- `[2]` **Mesa de 4 jogadores (2x2 em duplas)** — você joga em dupla com o `Parceiro` (bot) contra `Bot 1` e `Bot 2`
- `[3]` **Ver regras e manilhas**
- `[0]` **Sair**

### Controles durante a partida
- `[1..3]` — Jogar uma carta da sua mão (o limite acompanha o número de cartas restantes)
- `[4]` — Pedir **Truco** / **Seis** / **Nove** / **Doze** (quando permitido)
- `[5]` — Ver histórico recente de jogadas (lido da pilha `Stack` sem alterar os registros)
- `[0]` — Voltar ao menu / abandonar a partida

Ao receber um pedido de Truco/aumento, escolha `[1]` para aceitar, `[2]` para correr ou `[3]` para aumentar (quando o valor proposto for menor que 12).

### Regras resumidas
- **Baralho:** 40 cartas (`4, 5, 6, 7, Q, J, K, A, 2, 3` nos quatro naipes).
- **Manilhas fixas (da mais forte para a mais fraca):** `4♣` (Zap) > `7♥` (Copas) > `A♠` (Espadilha) > `7♦` (Ouros).
- **Disputa:** melhor de 3 vazas; partida até 12 pontos (`1 → 3 → 6 → 9 → 12`).
- **Mão de 11:** quando um jogador ou dupla atinge 11 pontos, vê suas cartas (e as do parceiro no 2x2) e decide se joga valendo 3 pontos ou corre (+1 ponto ao adversário).
- **Mão de Ferro (11 x 11):** cada jogador mantém sua mão oculta (cartas jogadas na mesa são exibidas normalmente) e a mão vale 1 ponto, sem pedidos de Truco.

## Documentação

- Documentação técnica detalhada (decisões de implementação, gerenciamento de memória, complexidades e status dos módulos): [`docs/README.md`](docs/README.md).
- Saída HTML gerada via Doxygen em `docs/html/index.html` (`make docs` ou `doxygen docs/Doxyfile`).

## Integrantes

- Andre Teixeira Fernandes dos Santos - 858481
- Davi Gusmão Araújo - 858912
- Diogo - 858484
- Lucas Hideki de Freitas Suzuki - 859789
- Thiago Santos de Andrade - 860127
