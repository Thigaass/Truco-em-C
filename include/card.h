/**
 * @file card.h
 * @brief Representação de cartas, naipes, manilhas fixas e comparação de força no Truco Mineiro.
 */
#ifndef CARD_H
#define CARD_H

#include <stddef.h>

/** Naipes do baralho de Truco. */
typedef enum {
    SUIT_DIAMONDS = 0, /**< Ouros */
    SUIT_SPADES,       /**< Espadas */
    SUIT_HEARTS,       /**< Copas */
    SUIT_CLUBS,        /**< Paus */
    SUIT_COUNT         /**< Quantidade total de naipes */
} Suit;

/** Valores do baralho de Truco (40 cartas) em ordem crescente de força base. */
typedef enum {
    RANK_4 = 0,
    RANK_5,
    RANK_6,
    RANK_7,
    RANK_Q,
    RANK_J,
    RANK_K,
    RANK_A,
    RANK_2,
    RANK_3,
    RANK_COUNT /**< Quantidade total de valores */
} Rank;

/** Representa uma carta do baralho de Truco. */
typedef struct card {
    Rank rank; /**< Valor da carta */
    Suit suit; /**< Naipe da carta */
} Card;

/**
 * @brief Aloca e inicializa uma carta.
 * @param rank Valor da carta.
 * @param suit Naipe da carta.
 * @return Ponteiro para a nova carta, ou NULL em caso de parâmetros inválidos ou falha de alocação.
 */
Card *card_create(Rank rank, Suit suit);

/**
 * @brief Libera a memória de uma carta alocada com card_create.
 * @param card Carta a liberar (NULL é ignorado).
 */
void card_destroy(Card *card);

/**
 * @brief Verifica se uma carta é uma das quatro manilhas fixas do Truco Mineiro.
 * @param card Carta avaliada.
 * @return 1 se for 4 de Paus (Zap), 7 de Copas, Ás de Espadas ou 7 de Ouros; 0 caso contrário ou se card for NULL.
 */
int card_is_manilha(const Card *card);

/**
 * @brief Calcula a força absoluta de uma carta no Truco Mineiro.
 * @details Cartas comuns variam de 0 (4) a 9 (3); manilhas fixas valem:
 *          7 de Ouros (10), Ás de Espadas (11), 7 de Copas (12) e 4 de Paus/Zap (13).
 * @param card Carta avaliada.
 * @return Valor inteiro positivo proporcional à força (maior vence), ou -1 se card for NULL.
 */
int card_strength(const Card *card);

/**
 * @brief Compara a força entre duas cartas no Truco Mineiro.
 * @param a Primeira carta.
 * @param b Segunda carta.
 * @return > 0 se a > b, < 0 se a < b, 0 se empatarem em força (ou se alguma for NULL).
 */
int card_compare(const Card *a, const Card *b);

/**
 * @brief Retorna a representação textual curta do valor da carta (ex.: "4", "Q", "A").
 * @param rank Valor da carta.
 * @return String estática com o nome do valor, ou "?" se inválido.
 */
const char *card_rank_name(Rank rank);

/**
 * @brief Retorna o nome/símbolo textual do naipe.
 * @param suit Naipe da carta.
 * @return String estática com o naipe, ou "?" se inválido.
 */
const char *card_suit_name(Suit suit);

/**
 * @brief Formata a carta para exibição legível no buffer informado.
 * @param card Carta a formatar.
 * @param buf Buffer de destino.
 * @param buf_size Tamanho total do buffer em bytes.
 * @return 1 em caso de sucesso, 0 se parâmetros inválidos ou buffer insuficiente.
 */
int card_to_string(const Card *card, char *buf, size_t buf_size);

#endif
