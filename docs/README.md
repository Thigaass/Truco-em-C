# Documentação Técnica — Truco em C

Documentação técnica do projeto prático de Estruturas de Dados. Este documento concentra as decisões de arquitetura, gerenciamento de memória, análise de complexidade e registro de alterações para avaliação.

## 1. Visão Geral e Regras

Aplicação de **Truco** em C desenvolvida para demonstrar a implementação, o encapsulamento e a utilização prática de Tipos Abstratos de Dados (TADs) lineares construídos pelo grupo:

- **Pilha (`Stack`)**: utilizada para o baralho (compra/topo) e para o histórico de rodadas/mãos.
- **Lista (`List` + `ListIter`)**: utilizada para a mão dos jogadores (remoção de cartas em posições intermediárias via iterador) e para as cartas jogadas na mesa.

### Regras adotadas
- **Modalidades:** mesa de 2 jogadores (1x1) ou mesa de 4 jogadores (2x2 em duplas: `Jogador & Parceiro` vs `Bot 1 & Bot 2`, sentido horário).
- **Baralho:** 40 cartas (`4, 5, 6, 7, Q, J, K, A, 2, 3` nos quatro naipes).
- **Manilhas fixas (ordem decrescente de força):** `4♣` (Zap) > `7♥` (Copas) > `A♠` (Espadilha) > `7♦` (Ouros).
- **Pontuação:** partida até 12 pontos; cada mão inicia valendo 1 ponto (`1 → 3 → 6 → 9 → 12`), com mão de 11 quando um dos lados atinge 11 pontos e mão de ferro em `11 x 11` (mão oculta valendo 1 ponto; cartas já jogadas ficam visíveis na mesa e no histórico).

---

## 2. Decisões de Implementação e Encapsulamento

- **Ponteiros opacos:** as interfaces públicas expõem apenas ponteiros para structs incompletas (`typedef struct stack *Stack;`, `typedef struct list *List;`, `typedef struct list_iter *ListIter;`).
- **Ocultação de representação:** os campos internos das estruturas (`struct stack`, `Node`, `struct list`, `struct list_iter`) ficam exclusivamente nos arquivos `.c` correspondentes.
- **Uso exclusivo da API pública:** os módulos da aplicação (`deck`, `player`, `game`, `ui`) não acessam nós, índices ou ponteiros internos das estruturas, interagindo apenas pelas funções declaradas em `stack.h` e `list.h`.
- **Nó sentinela e encadeamento duplo circular (`List`):** o nó sentinela elimina casos especiais para lista vazia, inserção/remoção nas extremidades e percurso circular.
- **Iterador (`ListIter`):** inserções e remoções em posições intermediárias são feitas exclusivamente por meio do iterador opaco, preservando o encapsulamento da lista.

---

## 3. Gerenciamento de Memória

- **Alocação dinâmica:** todos os nós da lista, iteradores e a estrutura/vetor da pilha são alocados dinamicamente no *heap* (`malloc`/`realloc`) com verificação de falha de alocação (`NULL` / retorno `0`).
- **Política de capacidade da pilha (`Stack`):**
  - Capacidade inicial mínima `MIN_CAPACITY = 8`.
  - Ao atingir a capacidade máxima em `stack_push`, o vetor dobra de tamanho (`2 * capacity`).
  - Ao reduzir a ocupação para `size <= capacity / 4` em `stack_pop` (acima de `MIN_CAPACITY`), o vetor é reduzido pela metade (`capacity / 2`), evitando desperdício de memória e oscilações (*thrashing*).
- **Propriedade dos dados armazenados:** `stack_destroy` e `list_destroy` liberam apenas a infraestrutura dos TADs (vetor/nós/sentinela/struct), não liberando os ponteiros `void *` armazenados. A liberação dos elementos de domínio (como `Card *`) é responsabilidade do módulo proprietário, evitando *double free* e vazamentos de memória.

---

## 4. Arquitetura e Estado dos Módulos

| Módulo | Arquivos | Responsabilidade | Status |
| :--- | :--- | :--- | :--- |
| **Pilha (TAD)** | `include/stack.h`, `src/stack.c` | Pilha genérica com vetor dinâmico e redimensionamento automático. | Finalizado (`stack_create`, `stack_destroy`, `stack_push`, `stack_pop`, `stack_top`, `stack_is_empty`, `stack_size`). |
| **Lista (TAD)** | `include/list.h`, `src/list.c` | Lista duplamente encadeada circular com sentinela e iterador opaco `ListIter`. | Finalizado (operações de extremidade, consultas e API completa de `ListIter`). |
| **Cartas** | `include/card.h`, `src/card.c` | Definição de naipes (`Suit`), valores (`Rank`), manilhas fixas, força e comparação de cartas. | Finalizado (`card_create`, `card_destroy`, `card_is_manilha`, `card_strength`, `card_compare`, `card_rank_name`, `card_suit_name`, `card_to_string`). |
| **Baralho** | `include/deck.h`, `src/deck.c` | Baralho de 40 cartas apoiado exclusivamente em `Stack`. | Finalizado (`DECK_FULL_SIZE`, `deck_create`, `deck_destroy`, `deck_reset`, `deck_shuffle`, `deck_draw`, `deck_peek`, `deck_return_card`, `deck_remaining`, `deck_is_empty`). |
| **Jogador / Bot** | `include/player.h`, `src/player.c` | Mão do jogador em `List` (descarte via `ListIter`), pontuação e heurísticas básicas. | Finalizado (manipulação da mão via `ListIter` e pontuação; as funções `player_bot_*` permanecem como heurísticas simples/fallback independentes, enquanto o motor `Game` utiliza `BotAI`). |
| **IA Adaptativa (`BotAI`)** | `include/bot_ai.h`, `src/bot_ai.c` | IA do bot traduzida de `BotAI.gd` (estilos por mão, contagem de manilhas vistas, memória de blefe, avaliação de cartas já na mesa e consciência de jogadores pendentes no 2x2). | Finalizado (integrado em `Game` e `main.c`). |
| **Motor do Jogo** | `include/game.h`, `src/game.c` | Regras do Truco em 2J (1x1) e 4J (2x2 em duplas), mesa (`List`), histórico (`Stack`), placar, vazas, apostas (`1→3→6→9→12`), mão de 11 e mão de ferro. | Finalizado (`Game` opaco com suporte a `GAME_MODE_2P` e `GAME_MODE_4P`, consultas por cadeira/dupla, negociação de Truco com atribuição exata de cadeira, integração `BotAI` e alternância de quem abre a mão). |
| **Interface Terminal** | `include/ui.h`, `src/ui.c` | Interface visual em terminal com cartas desenhadas, mesa 2J/4J (`ui_print_table`), barras de placar, ocultação da mão em mão de ferro e leitura segura de entrada com `strtol`. | Finalizado (`ui_prompt_menu`, `ui_print_table`, `ui_print_hand_state`, prompts de jogada/Truco/mão de 11 e histórico). |
| **Entrada Principal** | `src/main.c` | Loop principal da partida (2J e 4J), exibição de pontos exatos com teto de 12 e negociação de Truco sem avisos duplicados. | Finalizado (`run_match` integrado a `game.h` e `ui.h`). |
| **Build & Testes** | `Makefile`, `tests/test_adts.c`, `tests/test_game.c` | Automação de build e suítes unitárias em C11 (zero dependências externas, compatível com ASan/UBSan; substituível por `check` se `libcheck` for instalado). | Finalizado (`make`, `make test`, `make test-asan`, `make docs`). |

---

## 5. Complexidade das Operações

### Pilha (`Stack` — vetor dinâmico)

| Operação | Complexidade | Observação |
| :--- | :--- | :--- |
| `stack_create` | `O(1)` | Aloca struct e vetor inicial (`MIN_CAPACITY = 8`). |
| `stack_destroy` | `O(1)` | Libera o vetor e a struct da pilha. |
| `stack_push` | `O(1)` amortizado | `O(n)` no pior caso quando dobra a capacidade via `realloc`. |
| `stack_pop` | `O(1)` amortizado | `O(n)` no pior caso quando reduz a capacidade pela metade (`size <= capacity / 4`). |
| `stack_top` | `O(1)` | Acesso direto ao topo (`items[size - 1]`). |
| `stack_is_empty` | `O(1)` | Verifica `s == NULL \|\| s->size == 0`. |
| `stack_size` | `O(1)` | Retorna o campo `size`. |

### Lista (`List` e `ListIter` — duplamente encadeada circular com sentinela)

| Operação | Complexidade | Observação |
| :--- | :--- | :--- |
| `list_create` | `O(1)` | Aloca lista e nó sentinela apontando para si mesmo. |
| `list_destroy` | `O(n)` | Percorre e libera todos os nós da lista. |
| `list_insert_begin` / `list_insert_end` | `O(1)` | Inserção direta pelas referências do sentinela. |
| `list_remove_begin` / `list_remove_end` | `O(1)` | Remoção direta pelas referências do sentinela. |
| `list_front` / `list_back` | `O(1)` | Leitura direta via `sentinel->next` / `sentinel->back`. |
| `list_is_empty` / `list_size` | `O(1)` | Leitura direta do estado/tamanho. |
| `list_iter_begin` / `list_iter_end` | `O(1)` | Aloca iterador posicionado no primeiro/último elemento. |
| `list_iter_destroy` | `O(1)` | Libera a struct do iterador. |
| `list_iter_is_valid` / `list_iter_get` | `O(1)` | Verifica se não aponta para o sentinela e lê o valor. |
| `list_iter_next` / `list_iter_prev` | `O(1)` | Avança/recua um nó via ponteiros `next`/`back`. |
| `list_iter_insert_before` / `list_iter_insert_after` | `O(1)` | Ajusta ponteiros ao redor da posição atual do iterador. |
| `list_iter_remove` | `O(1)` | Remove o nó atual e avança o iterador para o próximo. |

---

## 6. Documentação Automática (Doxygen)

A documentação HTML das interfaces e implementações é gerada a partir de `docs/Doxyfile`:

```bash
doxygen docs/Doxyfile
```

O resultado é gerado em `docs/html/` (ponto de entrada: `docs/html/index.html`), devendo acompanhar o pacote de entrega final quando gerado.

---

## 7. Histórico de Alterações (Changelog)

- **Correções de lógica (Vaza 3 / 4J), UI segura, testes de regressão e documentação**
  - Corrigido exploit da Vaza 3 em `bot_ai.c` e `game.c`: quando a mão do bot fica vazia após jogar sua última carta na mesa, `bot_ai_evaluate_hand`, `bot_ai_decide_truco_response` e `game_bot_respond_truco` agora avaliam a carta já jogada na mesa (`bot_table_card_value`).
  - Adicionados os campos `bot_already_played`, `has_pending_opponents` e `has_pending_ally` em `BotAIState` (`include/bot_ai.h`) para impedir falsas vitórias/derrotas imediatas no modo 4J quando ainda há jogadores por agir na vaza.
  - Ajustada a heurística de parceiro no 4J (descarte com `3` ou manilha do aliado), atribuída corretamente a cadeira autora de aumento (`ultimo_bot_respondedor_seat`, diferenciando `Bot 1` e `Bot 2`), e removido aviso duplicado de aumento em `src/main.c`.
  - Corrigido `ui_read_int` em `src/ui.c` para usar `strtol` com validação completa de faixa/lixo, exibidas as cartas já jogadas na mesa e no histórico durante a mão de ferro (mantendo oculta a mão), e calculados os pontos exibidos no fim da mão pelo delta real respeitando o teto de 12.
  - Adicionadas dependências de `include/*.h` no `Makefile`, novos testes de borda em `tests/test_adts.c` e testes de regressão em `tests/test_game.c`, além da atualização de `README.md`, `docs/README.md`, docstrings em `include/game.h` e regeneração de `docs/html/`.
- **Mesa de 4 jogadores (2x2 em duplas) e nova interface visual no terminal**
  - Adicionado suporte a `GAME_MODE_2P` e `GAME_MODE_4P` em `Game` (`game_create_with_mode`, consultas por cadeira/dupla, rotação de 4 jogadores e pontuação compartilhada por dupla).
  - Reformulada a interface de terminal em `src/ui.c` com cartas em ASCII/UTF-8, destaque para manilhas, placar com barras de progresso e layout visual de mesa (`ui_print_table`) para 2 e 4 jogadores.
- **Tradução da IA (`BotAI.gd` → `bot_ai.c`) e correções de fluxo/UX**
  - Criado o módulo `include/bot_ai.h` / `src/bot_ai.c` traduzindo fielmente a lógica de `BotAI.gd` (estilos `EQUILIBRADO`/`AGRESSIVO`/`CAUTELOSO`/`MALANDRO`, memória de blefes entre mãos, contagem de manilhas vistas e avaliação de vitória garantida).
  - Corrigida a exibição da mão/mesa antes de responder a pedidos de Truco do bot (`ui_prompt_truco_response`), adicionado limite de pontuação em `GAME_WINNING_SCORE` (12), jogada cega do bot em mão de ferro e saída segura em EOF durante negociações de Truco.
- **Conclusão do motor `Game`, interface `UI`, `main.c`, `Makefile` e testes unitários**
  - Expandido o TAD `Game` (`include/game.h`, `src/game.c`) com consultas de estado, apostas de Truco (`1 → 3 → 6 → 9 → 12`), mão de 11, mão de ferro, alternância de quem abre a mão, jogada do bot e leitura não destrutiva do histórico (`Stack`).
  - Criado o módulo de interface em terminal (`include/ui.h`, `src/ui.c`) e integrado o loop completo da partida em `src/main.c`.
  - Adicionados `Makefile`, `.gitignore` e testes unitários em C11 (`tests/test_adts.c` e `tests/test_game.c`) com suporte a ASan/UBSan (`make test-asan`).
- **PRs #7, #8 e #9 (reorganização, base de `main.c` e motor inicial `Game`)**
  - Movidos `stack.h`/`list.h` para `include/` e `stack.c`/`list.c` para `src/` (PR #7).
  - Adicionada a base inicial de `src/main.c` (PR #8).
  - Adicionada a primeira versão de `include/game.h` e `src/game.c` com controle básico de vazas, mesa (`List`) e histórico (`Stack`) (PR #9).
- **Conclusão dos TADs base (`stack.c`, `list.c`) e camada de domínio (`card.c`, `player.c`)**
  - Implementada `stack_size` em `stack.c`, concluindo a API pública de `stack.h`.
  - Concluída a implementação de `list.c` com remoções nas extremidades, consultas (`list_front`, `list_back`, `list_is_empty`, `list_size`) e todas as operações do iterador opaco `ListIter`.
  - Implementado `src/card.c` com criação/destruição de cartas, manilhas fixas do Truco Mineiro, cálculo/comparação de força e formatação textual.
  - Implementado `src/player.c` com gerenciamento da mão exclusivamente via `List` e `ListIter`, controle de placar e heurísticas de jogada e truco do bot.
- **Finalização de `deck.h` e `player.h`**
  - Finalizada a API de `include/deck.h` com `DECK_FULL_SIZE`, `deck_peek` e `deck_return_card`, mantendo `src/deck.c` sincronizado.
  - Finalizada a interface pública de `include/player.h` com manipulação da mão (`ListIter`), pontuação e decisões do bot (`TrucoDecision`).
- **Baralho (40 cartas) e base de `player.h`**
  - Criados `include/deck.h` e `src/deck.c` inicializando as 40 cartas do Truco exclusivamente por meio da API de `stack.h` e `card.h`.
  - Criada a base inicial (incompleta) de `include/player.h` com `Player`, `PlayerType`, criação/destruição e manipulação inicial da mão.
- **Inicial**
  - Definida a API pública completa de `stack.h` (com `stack_size`) e `list.h` (com remoções nas extremidades, consultas e `ListIter`).
  - Criada a interface inicial de cartas em `include/card.h` (naipes, valores, manilhas fixas e comparação de força).
  - Configurados `docs/Doxyfile` (saída em `docs/html/`) e esta documentação técnica em `docs/README.md`.
