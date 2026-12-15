/**
 * @file deck.h
 * @brief TAD baralho de 40 cartas do Truco apoiado exclusivamente em Stack.
 */
#ifndef DECK_H
#define DECK_H

#include "card.h"

/** Tipo opaco do baralho. */
typedef struct deck *Deck;

/**
 * @brief Cria e inicializa um baralho com as 40 cartas do Truco.
 * @return Novo baralho, ou NULL em caso de falha de alocação.
 */
Deck deck_create(void);

/**
 * @brief Libera o baralho e todas as cartas ainda contidas nele.
 * @param d Baralho a destruir (NULL é ignorado).
 */
void deck_destroy(Deck d);

/**
 * @brief Descarta eventuais cartas restantes e repopula o baralho com as 40 cartas.
 * @param d Baralho.
 * @return 1 em caso de sucesso, 0 em caso de falha ou d NULL.
 */
int deck_reset(Deck d);

/**
 * @brief Embaralha as cartas atualmente presentes no baralho.
 * @param d Baralho.
 * @return 1 em caso de sucesso, 0 em caso de falha ou d NULL.
 */
int deck_shuffle(Deck d);

/**
 * @brief Compra (remove e retorna) a carta do topo do baralho.
 * @param d Baralho.
 * @return Ponteiro para a carta comprada (propriedade transferida ao chamador), ou NULL se vazio/inválido.
 */
Card *deck_draw(Deck d);

/**
 * @brief Retorna a quantidade de cartas restantes no baralho.
 * @param d Baralho.
 * @return Número de cartas no baralho, ou 0 se d for NULL.
 */
unsigned deck_remaining(Deck d);

/**
 * @brief Verifica se o baralho está vazio.
 * @param d Baralho.
 * @return 1 se estiver vazio ou for NULL, 0 caso contrário.
 */
int deck_is_empty(Deck d);

#endif
