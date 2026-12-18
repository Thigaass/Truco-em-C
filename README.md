# Truco em C

Projeto prático de Estruturas de Dados: implementação de um jogo de **Truco Mineiro** em C utilizando Tipos Abstratos de Dados (TADs) próprios — **Pilha** em vetor dinâmico e **Lista** duplamente encadeada circular com nó sentinela e iterador.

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

## Documentação

- Documentação técnica detalhada (decisões de implementação, gerenciamento de memória, complexidades e status dos módulos): [`docs/README.md`](docs/README.md).
- Saída HTML gerada via Doxygen em `docs/html/index.html` (`make docs` ou `doxygen docs/Doxyfile`).

## Integrantes

- Andre Teixeira Fernandes dos Santos - 858481
- Davi Gusmão Araújo - 858912
- Diogo - 858484
- Lucas Hideki de Freitas Suzuki - 859789
- Thiago Santos de Andrade - 860127
