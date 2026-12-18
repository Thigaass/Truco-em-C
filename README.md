# Truco em C

Projeto prático de Estruturas de Dados: implementação de um jogo de **Truco** em C utilizando Tipos Abstratos de Dados (TADs) próprios — **Pilha** em vetor dinâmico e **Lista** duplamente encadeada circular com nó sentinela e iterador.

## Estrutura atual

- `stack.h` / `stack.c` — TAD Pilha genérica com redimensionamento dinâmico (finalizado).
- `list.h` / `list.c` — TAD Lista duplamente encadeada circular com sentinela e `ListIter` (finalizado).
- `include/card.h` / `src/card.c` — Cartas, naipes, manilhas fixas e comparação de força (finalizado).
- `include/deck.h` / `src/deck.c` — TAD Baralho de 40 cartas usando exclusivamente `Stack` (finalizado).
- `include/player.h` / `src/player.c` — TAD Jogador (`Player`: mão via `ListIter`, pontuação e IA do bot) (finalizado).
- `docs/` — Documentação técnica ([`docs/README.md`](docs/README.md)) e configuração do Doxygen (`docs/Doxyfile`).

## Documentação

- Documentação técnica detalhada (decisões de implementação, gerenciamento de memória, complexidades e status dos módulos): [`docs/README.md`](docs/README.md).
- Para gerar a documentação HTML via Doxygen (saída em `docs/html/index.html`):

```bash
doxygen docs/Doxyfile
```

## Integrantes

- Andre Teixeira Fernandes dos Santos - 858481
- Davi
- Diogo - 858484
- Lucas Hideki de Freitas Suzuki - 859789
- Thiago Santos de Andrade - 860127
