/**
 * @file game.h
 * @brief Interface pública do TAD motor de jogo do Truco Mineiro.
 */
#ifndef GAME_H
#define GAME_H

#include "card.h"
#include "player.h"

/** Pontuação necessária para vencer uma partida de Truco. */
#define GAME_WINNING_SCORE 12

/** Quantidade de cartas distribuídas para cada jogador em uma mão. */
#define GAME_HAND_SIZE 3

/** Quantidade máxima de jogadores suportados na mesa. */
#define GAME_MAX_PLAYERS 4

/** Tipo opaco do controlador de partida. */
typedef struct game *Game;

/** Modalidade da mesa (2 jogadores 1x1 ou 4 jogadores em duplas 2x2). */
typedef enum {
    GAME_MODE_2P = 2, /**< Mesa de 2 jogadores (1 humano vs 1 bot) */
    GAME_MODE_4P = 4  /**< Mesa de 4 jogadores (1 humano + 3 bots, 2 duplas) */
} GameMode;

/** Resultado de uma vaza, mão ou partida. */
typedef enum {
    GAME_ERROR = -1, /**< Erro de estado ou parâmetro inválido */
    GAME_DRAW,       /**< Empate (cangou) */
    GAME_HUMAN_WIN,  /**< Vitória do jogador humano */
    GAME_BOT_WIN,    /**< Vitória do bot */
    GAME_PENDING     /**< Disputa ainda em andamento */
} GameResult;

/** Modalidade especial da mão atual conforme o placar. */
typedef enum {
    HAND_NORMAL = 0,   /**< Mão comum, iniciando em 1 ponto e permitindo Truco */
    HAND_MAO_DE_11,    /**< Um jogador está com 11 pontos (decide se joga valendo 3) */
    HAND_MAO_DE_FERRO  /**< Ambos estão com 11 pontos (mão às escuras valendo 1) */
} GameHandMode;

/** Registro de uma jogada armazenada na pilha de histórico. */
typedef struct game_history_entry {
    PlayerType player; /**< Jogador que efetuou a jogada */
    unsigned seat;     /**< Índice da cadeira (0..num_players-1) que efetuou a jogada */
    Card card;         /**< Cópia da carta jogada */
    unsigned trick;    /**< Número da vaza (1 a 3) em que a carta foi jogada */
} GameHistoryEntry;

/**
 * @brief Cria uma nova instância de jogo com baralho, jogadores, mesa e histórico (modo 2P).
 * @param human_name Nome do jogador humano.
 * @return Novo objeto Game, ou NULL em caso de falha de alocação ou nome inválido.
 */
Game game_create(const char *human_name);

/**
 * @brief Cria uma nova instância de jogo na modalidade informada (2 ou 4 jogadores).
 * @param human_name Nome do jogador humano.
 * @param mode GAME_MODE_2P (1x1) ou GAME_MODE_4P (2x2 em duplas).
 * @return Novo objeto Game, ou NULL em caso de falha de alocação, modo ou nome inválido.
 */
Game game_create_with_mode(const char *human_name, GameMode mode);

/**
 * @brief Retorna a modalidade da mesa (GAME_MODE_2P ou GAME_MODE_4P).
 * @param g Jogo.
 * @return Modalidade configurada (GAME_MODE_2P por padrão se g for NULL).
 */
GameMode game_mode(Game g);

/**
 * @brief Retorna a quantidade de jogadores na mesa (2 ou 4).
 * @param g Jogo.
 * @return Número de jogadores, ou 0 se g for NULL.
 */
unsigned game_num_players(Game g);

/**
 * @brief Retorna o objeto Player na cadeira informada (0..num_players-1).
 * @param g Jogo.
 * @param seat Índice da cadeira.
 * @return Ponteiro para o Player, ou NULL se inválido.
 */
Player game_player_at(Game g, unsigned seat);

/**
 * @brief Retorna o índice da cadeira que deve jogar na vez atual.
 * @param g Jogo.
 * @return Cadeira atual (0..num_players-1), ou 0 se g for NULL.
 */
unsigned game_current_seat(Game g);

/**
 * @brief Retorna o índice da dupla da cadeira informada (0 = dupla do humano, 1 = adversária).
 * @param g Jogo.
 * @param seat Índice da cadeira.
 * @return 0 ou 1 (0 por padrão se g for NULL).
 */
unsigned game_player_team(Game g, unsigned seat);

/**
 * @brief Indica se a cadeira informada é controlada pelo jogador humano.
 * @param g Jogo.
 * @param seat Índice da cadeira.
 * @return 1 se humano, 0 caso contrário.
 */
int game_is_seat_human(Game g, unsigned seat);

/**
 * @brief Retorna a pontuação acumulada da dupla informada (0 ou 1).
 * @param g Jogo.
 * @param team Índice da dupla (0 = humana, 1 = adversária).
 * @return Pontos da dupla, ou 0 se inválido.
 */
unsigned game_team_score(Game g, unsigned team);

/**
 * @brief Consulta uma carta na mesa pelo índice e informa a cadeira dona da carta.
 * @param g Jogo.
 * @param index Índice da carta na mesa (0..game_table_size(g)-1).
 * @param seat_out Ponteiro opcional que recebe o índice da cadeira dona da carta.
 * @return Ponteiro somente leitura para a carta na mesa, ou NULL se inexistente.
 */
const Card *game_table_card_at(Game g, unsigned index, unsigned *seat_out);

/**
 * @brief Retorna o índice da cadeira autora do pedido de Truco pendente.
 * @param g Jogo.
 * @return Índice da cadeira (0 por padrão se inválido ou sem pedido pendente).
 */
unsigned game_truco_requester_seat(Game g);

/**
 * @brief Libera todos os recursos associados ao jogo.
 * @param g Jogo a destruir (NULL é ignorado).
 */
void game_destroy(Game g);

/**
 * @brief Reinicia placares, mãos, mesa e histórico para iniciar uma nova partida.
 * @param g Jogo (NULL é ignorado).
 */
void game_reset(Game g);

/**
 * @brief Embaralha e distribui 3 cartas para cada jogador para iniciar uma nova mão.
 * @details Alterna automaticamente o jogador que abre a mão e detecta mão de 11 / mão de ferro.
 * @param g Jogo.
 * @return 1 em caso de sucesso, 0 se inválido, partida encerrada ou mão anterior em aberto.
 */
int game_deal_cards(Game g);

/**
 * @brief Joga a carta no índice informado da mão do jogador da vez para a mesa.
 * @param g Jogo.
 * @param index Índice 0-based da carta na mão do jogador atual.
 * @return 1 em caso de sucesso, 0 se jogada inválida ou houver decisão pendente (Truco/mão de 11).
 */
int game_play_card(Game g, unsigned index);

/**
 * @brief Executa a jogada do bot usando sua heurística e o estado atual da mesa.
 * @param g Jogo.
 * @param played_out Ponteiro opcional que recebe uma cópia da carta jogada pelo bot.
 * @return 1 em caso de sucesso, 0 se não for a vez do bot ou a jogada não puder ocorrer.
 */
int game_play_bot_card(Game g, Card *played_out);

/**
 * @brief Resolve a vaza atual quando todos os jogadores da mesa colocaram uma carta.
 * @param g Jogo.
 * @return GAME_HUMAN_WIN, GAME_BOT_WIN, GAME_DRAW ou GAME_ERROR se a mesa não estiver completa.
 */
GameResult game_resolve_round(Game g);

/**
 * @brief Avalia se a mão atual terminou e contabiliza os pontos em disputa ao vencedor.
 * @param g Jogo.
 * @return Vencedor da mão (GAME_HUMAN_WIN, GAME_BOT_WIN, GAME_DRAW), GAME_PENDING ou GAME_ERROR.
 */
GameResult game_resolve_hand(Game g);

/**
 * @brief Verifica se algum jogador ou dupla atingiu a pontuação vencedora (GAME_WINNING_SCORE).
 * @param g Jogo.
 * @return 1 se a partida terminou, 0 caso contrário ou se g for NULL.
 */
int game_is_over(Game g);

/**
 * @brief Calcula o próximo valor na escada de apostas do Truco (1 -> 3 -> 6 -> 9 -> 12).
 * @param current_stake Valor atual da aposta.
 * @return Próximo valor da escada, ou 0 se current_stake já for 12 ou inválido.
 */
unsigned game_next_stake(unsigned current_stake);

/**
 * @brief Verifica se o jogador informado pode pedir Truco ou aumento no estado atual.
 * @param g Jogo.
 * @param requester Jogador solicitante.
 * @return 1 se permitido, 0 caso contrário.
 */
int game_can_request_truco(Game g, PlayerType requester);

/**
 * @brief Inicia um pedido de Truco ou aumento da aposta atual.
 * @param g Jogo.
 * @param requester Jogador que pede o aumento.
 * @return 1 em caso de sucesso, 0 se o pedido não for permitido no estado atual.
 */
int game_request_truco(Game g, PlayerType requester);

/**
 * @brief Registra a resposta ao pedido de Truco pendente.
 * @param g Jogo.
 * @param decision TRUCO_FOLD (correr), TRUCO_ACCEPT (aceitar) ou TRUCO_RAISE (aumentar).
 * @return 1 em caso de sucesso, 0 se não houver pedido pendente ou aumento inválido (já em 12).
 */
int game_respond_truco(Game g, TrucoDecision decision);

/**
 * @brief Indica se há um pedido de Truco aguardando resposta.
 * @param g Jogo.
 * @return 1 se houver pedido pendente, 0 caso contrário.
 */
int game_has_pending_truco(Game g);

/**
 * @brief Retorna o autor do pedido de Truco atualmente pendente.
 * @param g Jogo.
 * @return PlayerType do autor do pedido (PLAYER_HUMAN por padrão se inválido).
 */
PlayerType game_truco_requester(Game g);

/**
 * @brief Retorna o valor proposto pelo pedido de Truco atualmente pendente.
 * @param g Jogo.
 * @return Valor proposto (3, 6, 9 ou 12), ou 0 se não houver pedido pendente.
 */
unsigned game_pending_stake(Game g);

/**
 * @brief Retorna a modalidade da mão atual (normal, mão de 11 ou mão de ferro).
 * @param g Jogo.
 * @return Valor de GameHandMode (HAND_NORMAL por padrão se g for NULL).
 */
GameHandMode game_hand_mode(Game g);

/**
 * @brief Indica se a mão de 11 aguarda decisão do jogador com 11 pontos.
 * @param g Jogo.
 * @return 1 se houver decisão pendente, 0 caso contrário.
 */
int game_is_mao_de_11_pending(Game g);

/**
 * @brief Retorna qual jogador ou dupla está na mão de 11 (com 11 pontos).
 * @param g Jogo.
 * @return PlayerType correspondente (PLAYER_HUMAN = dupla 0, PLAYER_BOT = dupla 1; PLAYER_HUMAN por padrão se inválido).
 */
PlayerType game_mao_de_11_player(Game g);

/**
 * @brief Registra a decisão na mão de 11 (jogar valendo 3 pontos ou correr).
 * @param g Jogo.
 * @param accept Diferente de zero para aceitar jogar valendo 3; 0 para correr (+1 ponto ao oponente).
 * @return 1 em caso de sucesso, 0 se não houver decisão de mão de 11 pendente.
 */
int game_respond_mao_de_11(Game g, int accept);

/**
 * @brief Retorna o objeto Player correspondente ao perfil informado.
 * @param g Jogo.
 * @param type Perfil desejado (PLAYER_HUMAN ou PLAYER_BOT).
 * @return Ponteiro para o Player, ou NULL se g for NULL ou tipo inválido.
 */
Player game_player(Game g, PlayerType type);

/**
 * @brief Retorna quem deve agir na jogada atual.
 * @param g Jogo.
 * @return PLAYER_HUMAN ou PLAYER_BOT (PLAYER_HUMAN por padrão se g for NULL).
 */
PlayerType game_current_turn(Game g);

/**
 * @brief Retorna o número da vaza atual (1 a 3).
 * @param g Jogo.
 * @return Número da vaza, ou 0 se g for NULL.
 */
unsigned game_current_trick(Game g);

/**
 * @brief Retorna o valor atualmente aceito em disputa na mão (1, 3, 6, 9 ou 12).
 * @param g Jogo.
 * @return Valor da mão, ou 0 se g for NULL.
 */
unsigned game_stake(Game g);

/**
 * @brief Retorna quantas vazas o jogador ou dupla especificado venceu na mão atual.
 * @param g Jogo.
 * @param type Perfil da equipe (PLAYER_HUMAN = dupla 0, PLAYER_BOT = dupla 1).
 * @return Quantidade de vazas vencidas (0 se inválido).
 */
unsigned game_tricks_won(Game g, PlayerType type);

/**
 * @brief Indica se a mão atual já foi encerrada.
 * @param g Jogo.
 * @return 1 se encerrada (ou antes da primeira distribuição), 0 se em andamento ou g for NULL.
 */
int game_is_hand_over(Game g);

/**
 * @brief Retorna o resultado final da última/atual mão.
 * @param g Jogo.
 * @return GameResult da mão, ou GAME_ERROR se g for NULL.
 */
GameResult game_hand_winner(Game g);

/**
 * @brief Retorna o vencedor da partida completa, caso já tenha terminado.
 * @param g Jogo.
 * @return GAME_HUMAN_WIN, GAME_BOT_WIN, GAME_PENDING ou GAME_ERROR se g for NULL.
 */
GameResult game_match_winner(Game g);

/**
 * @brief Retorna a quantidade de cartas atualmente sobre a mesa (0..game_num_players(g)).
 * @param g Jogo.
 * @return Quantidade de cartas na mesa, ou 0 se g for NULL.
 */
unsigned game_table_size(Game g);

/**
 * @brief Consulta uma carta atualmente na mesa pelo índice (0..game_table_size(g)-1).
 * @param g Jogo.
 * @param index Índice da carta na mesa.
 * @param owner_out Ponteiro opcional que recebe o jogador dono da carta consultada.
 * @return Ponteiro somente leitura para a carta na mesa, ou NULL se inexistente.
 */
const Card *game_table_card(Game g, unsigned index, PlayerType *owner_out);

/**
 * @brief Retorna a quantidade de jogadas registradas na pilha de histórico da partida.
 * @param g Jogo.
 * @return Quantidade de entradas no histórico, ou 0 se g for NULL.
 */
unsigned game_history_size(Game g);

/**
 * @brief Copia até max_entries jogadas mais recentes do histórico sem alterar a pilha.
 * @param g Jogo.
 * @param out Vetor de destino (ordem da mais recente para a mais antiga).
 * @param max_entries Capacidade máxima de entradas em out.
 * @return Quantidade de entradas copiadas para out.
 */
unsigned game_get_recent_history(Game g, GameHistoryEntry *out, unsigned max_entries);

/**
 * @brief Consulta a IA adaptativa do bot para saber se deseja pedir Truco ou aumento.
 * @param g Jogo.
 * @return 1 se o bot decidir pedir Truco/aumento no estado atual, 0 caso contrário.
 */
int game_bot_wants_truco(Game g);

/**
 * @brief Consulta a IA adaptativa do bot para responder a um pedido de Truco pendente.
 * @param g Jogo.
 * @return TRUCO_FOLD, TRUCO_ACCEPT ou TRUCO_RAISE (TRUCO_FOLD se inválido/sem pedido).
 */
TrucoDecision game_bot_respond_truco(Game g);

/**
 * @brief Consulta a IA adaptativa do bot para decidir se aceita jogar a mão de 11.
 * @param g Jogo.
 * @return 1 se o bot decidir jogar valendo 3 pontos, 0 se correr ou estado inválido.
 */
int game_bot_accepts_mao_de_11(Game g);

#endif
