/**
 * @file player.h
 * @brief Interface pública do TAD jogador (humano ou bot) no Truco.
 */
#ifndef PLAYER_H
#define PLAYER_H

#include "card.h"

/** Tipo opaco do jogador. */
typedef struct player *Player;

/** Perfil de controle do jogador. */
typedef enum {
    PLAYER_HUMAN = 0, /**< Jogador humano (entrada via terminal) */
    PLAYER_BOT        /**< Jogador controlado por IA */
} PlayerType;

/** Decisão de resposta a um pedido de truco ou aumento de aposta. */
typedef enum {
    TRUCO_FOLD = 0, /**< Correr (desistir da mão atual) */
    TRUCO_ACCEPT,   /**< Aceitar a aposta proposta */
    TRUCO_RAISE     /**< Pedir aumento sobre a aposta proposta */
} TrucoDecision;

/**
 * @brief Cria um jogador com nome, perfil, pontuação zerada e mão inicialmente vazia.
 * @param name Nome do jogador.
 * @param type Tipo do jogador (humano ou bot).
 * @return Novo jogador, ou NULL em caso de parâmetros inválidos ou falha de alocação.
 */
Player player_create(const char *name, PlayerType type);

/**
 * @brief Libera o jogador e todas as cartas restantes em sua mão.
 * @param p Jogador a destruir (NULL é ignorado).
 */
void player_destroy(Player p);

/**
 * @brief Retorna o nome do jogador.
 * @param p Jogador.
 * @return String com o nome, ou NULL se p for NULL.
 */
const char *player_name(Player p);

/**
 * @brief Retorna o tipo (humano ou bot) do jogador.
 * @param p Jogador.
 * @return Valor de PlayerType (PLAYER_HUMAN por padrão se p for NULL).
 */
PlayerType player_type(Player p);

/**
 * @brief Adiciona uma carta à mão do jogador.
 * @param p Jogador.
 * @param card Carta recebida.
 * @return 1 em caso de sucesso, 0 em caso de falha ou parâmetros inválidos.
 */
int player_receive_card(Player p, Card *card);

/**
 * @brief Remove e retorna a carta da mão no índice informado (0-based) via iterador.
 * @param p Jogador.
 * @param index Índice da carta na mão (0 <= index < player_hand_size(p)).
 * @return Ponteiro para a carta jogada (propriedade transferida ao chamador), ou NULL se inválido.
 */
Card *player_play_card(Player p, unsigned index);

/**
 * @brief Consulta uma carta da mão no índice informado (0-based) sem removê-la.
 * @param p Jogador.
 * @param index Índice da carta na mão (0 <= index < player_hand_size(p)).
 * @return Ponteiro somente leitura para a carta, ou NULL se p for NULL ou index inválido.
 */
const Card *player_get_card(Player p, unsigned index);

/**
 * @brief Remove e libera todas as cartas atualmente na mão do jogador.
 * @param p Jogador (NULL é ignorado).
 */
void player_clear_hand(Player p);

/**
 * @brief Retorna a quantidade de cartas atualmente na mão do jogador.
 * @param p Jogador.
 * @return Número de cartas na mão, ou 0 se p for NULL.
 */
unsigned player_hand_size(Player p);

/**
 * @brief Verifica se o jogador ainda possui cartas na mão.
 * @param p Jogador.
 * @return 1 se a mão não estiver vazia, 0 se estiver vazia ou p for NULL.
 */
int player_has_cards(Player p);

/**
 * @brief Retorna a pontuação atual do jogador na partida.
 * @param p Jogador.
 * @return Pontos acumulados, ou 0 se p for NULL.
 */
unsigned player_score(Player p);

/**
 * @brief Soma pontos à pontuação atual do jogador.
 * @param p Jogador (NULL é ignorado).
 * @param points Quantidade de pontos a adicionar.
 */
void player_add_score(Player p, unsigned points);

/**
 * @brief Zera a pontuação do jogador.
 * @param p Jogador (NULL é ignorado).
 */
void player_reset_score(Player p);

/**
 * @brief Escolhe o índice (0-based) da carta que o bot deve jogar na vaza atual.
 * @param bot Jogador bot.
 * @param opponent_card Carta já jogada pelo oponente na vaza, ou NULL se o bot abrir a vaza.
 * @return Índice da carta escolhida na mão (0 por padrão se parâmetros inválidos).
 */
unsigned player_bot_choose_card(Player bot, const Card *opponent_card);

/**
 * @brief Avalia se o bot deseja pedir truco ou aumento da aposta atual.
 * @param bot Jogador bot.
 * @param current_stake Valor atual em disputa na mão (1, 3, 6, 9 ou 12).
 * @return 1 se decidir pedir truco/aumento, 0 caso contrário.
 */
int player_bot_wants_truco(Player bot, unsigned current_stake);

/**
 * @brief Decide a resposta do bot diante de um pedido de truco ou aumento.
 * @param bot Jogador bot.
 * @param proposed_stake Valor proposto pela aposta (3, 6, 9 ou 12).
 * @return TRUCO_FOLD, TRUCO_ACCEPT ou TRUCO_RAISE.
 */
TrucoDecision player_bot_respond_truco(Player bot, unsigned proposed_stake);

#endif
