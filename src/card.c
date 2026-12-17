#include <stdio.h>
#include <stdlib.h>
#include "card.h"

static int is_valid_rank(Rank rank)
{
    return (unsigned)rank < (unsigned)RANK_COUNT;
}

static int is_valid_suit(Suit suit)
{
    return (unsigned)suit < (unsigned)SUIT_COUNT;
}

Card *card_create(Rank rank, Suit suit)
{
    if (!is_valid_rank(rank) || !is_valid_suit(suit))
    {
        return NULL;
    }

    Card *c = malloc(sizeof *c);
    if (c == NULL)
        return NULL;

    c->rank = rank;
    c->suit = suit;
    return c;
}

void card_destroy(Card *card)
{
    free(card);
}

int card_is_manilha(const Card *card)
{
    if (card == NULL)
        return 0;

    return (card->rank == RANK_4 && card->suit == SUIT_CLUBS) ||
           (card->rank == RANK_7 && card->suit == SUIT_HEARTS) ||
           (card->rank == RANK_A && card->suit == SUIT_SPADES) ||
           (card->rank == RANK_7 && card->suit == SUIT_DIAMONDS);
}

int card_strength(const Card *card)
{
    if (card == NULL || !is_valid_rank(card->rank) || !is_valid_suit(card->suit))
    {
        return -1;
    }

    if (card->rank == RANK_4 && card->suit == SUIT_CLUBS)
        return 13; /* Zap */
    if (card->rank == RANK_7 && card->suit == SUIT_HEARTS)
        return 12; /* 7 de Copas */
    if (card->rank == RANK_A && card->suit == SUIT_SPADES)
        return 11; /* Espadilha */
    if (card->rank == RANK_7 && card->suit == SUIT_DIAMONDS)
        return 10; /* 7 de Ouros */

    return (int)card->rank; /* 0 (4) a 9 (3) */
}

int card_compare(const Card *a, const Card *b)
{
    if (a == NULL || b == NULL)
        return 0;

    int sa = card_strength(a);
    int sb = card_strength(b);
    if (sa < 0 || sb < 0)
        return 0;

    return (sa > sb) - (sa < sb);
}

const char *card_rank_name(Rank rank)
{
    static const char *const names[RANK_COUNT] = {
        "4", "5", "6", "7", "Q", "J", "K", "A", "2", "3"};

    if (!is_valid_rank(rank))
        return "?";
    return names[rank];
}

const char *card_suit_name(Suit suit)
{
    static const char *const names[SUIT_COUNT] = {
        "Ouros", "Espadas", "Copas", "Paus"};

    if (!is_valid_suit(suit))
        return "?";
    return names[suit];
}

int card_to_string(const Card *card, char *buf, size_t buf_size)
{
    if (card == NULL || buf == NULL || buf_size == 0)
        return 0;
    if (!is_valid_rank(card->rank) || !is_valid_suit(card->suit))
        return 0;

    int written = snprintf(buf, buf_size, "%s de %s",
                           card_rank_name(card->rank),
                           card_suit_name(card->suit));

    return written > 0 && (size_t)written < buf_size;
}
