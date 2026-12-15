/**
 * @file player.h
 * @brief Interface base do TAD jogador (humano ou bot) no Truco.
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

/**
 * @brief Cria um jogador com nome, perfil e mão inicialmente vazia.
 * @param name Nome do jogador.
 * @param type Tipo do jogador (humano ou bot).
 * @return Novo jogador, ou NULL em caso de parâmetros inválidos ou falha de alocação.
 */
Player player_create(const char *name, PlayerType type);

/**
 * @brief Libera o jogador e as cartas restantes em sua mão.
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
 * @brief Retorna a quantidade de cartas atualmente na mão do jogador.
 * @param p Jogador.
 * @return Número de cartas na mão, ou 0 se p for NULL.
 */
unsigned player_hand_size(Player p);

/* TODO: adicionar descarte de carta via ListIter, limpeza da mão, pontuação e decisões do bot */

#endif
