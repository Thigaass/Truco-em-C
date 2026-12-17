#include <stdlib.h>
#include <string.h>
#include "player.h"
#include "list.h"

struct player
{
    char *name;
    PlayerType type;
    List hand;
    unsigned score;
};

/* Posiciona um iterador no índice desejado (chamador deve destruir o iterador). */
static ListIter iter_at_index(List hand, unsigned index)
{
    if (hand == NULL || index >= list_size(hand))
        return NULL;

    ListIter it = list_iter_begin(hand);
    if (it == NULL)
        return NULL;

    for (unsigned i = 0; i < index; i++)
    {
        if (!list_iter_next(it))
        {
            list_iter_destroy(it);
            return NULL;
        }
    }

    return it;
}

/* Avalia a mão do bot em uma única passagem usando ListIter. */
static void evaluate_hand(Player bot, unsigned *manilhas, unsigned *strong,
                          int *max_strength, double *avg_strength)
{
    *manilhas = 0;
    *strong = 0;
    *max_strength = -1;
    *avg_strength = 0.0;

    if (bot == NULL || !player_has_cards(bot))
        return;

    ListIter it = list_iter_begin(bot->hand);
    if (it == NULL)
        return;

    unsigned count = 0;
    int sum = 0;
    void *elem = NULL;

    while (list_iter_is_valid(it))
    {
        if (list_iter_get(it, &elem) && elem != NULL)
        {
            const Card *c = (const Card *)elem;
            int s = card_strength(c);
            if (s >= 0)
            {
                sum += s;
                count++;
                if (s > *max_strength)
                    *max_strength = s;
                if (card_is_manilha(c))
                    (*manilhas)++;
                if (s >= 8)
                    (*strong)++; /* 2, 3 ou manilha */
            }
        }
        list_iter_next(it);
    }

    list_iter_destroy(it);

    if (count > 0)
    {
        *avg_strength = (double)sum / (double)count;
    }
}

Player player_create(const char *name, PlayerType type)
{
    if (name == NULL || name[0] == '\0')
        return NULL;
    if (type != PLAYER_HUMAN && type != PLAYER_BOT)
        return NULL;

    Player p = malloc(sizeof *p);
    if (p == NULL)
        return NULL;

    size_t len = strlen(name) + 1;
    p->name = malloc(len);
    if (p->name == NULL)
    {
        free(p);
        return NULL;
    }
    memcpy(p->name, name, len);

    p->hand = list_create();
    if (p->hand == NULL)
    {
        free(p->name);
        free(p);
        return NULL;
    }

    p->type = type;
    p->score = 0;
    return p;
}

void player_destroy(Player p)
{
    if (p == NULL)
        return;

    player_clear_hand(p);
    list_destroy(p->hand);
    free(p->name);
    free(p);
}

const char *player_name(Player p)
{
    if (p == NULL)
        return NULL;
    return p->name;
}

PlayerType player_type(Player p)
{
    if (p == NULL)
        return PLAYER_HUMAN;
    return p->type;
}

int player_receive_card(Player p, Card *card)
{
    if (p == NULL || card == NULL)
        return 0;
    return list_insert_end(p->hand, card);
}

Card *player_play_card(Player p, unsigned index)
{
    if (p == NULL)
        return NULL;

    ListIter it = iter_at_index(p->hand, index);
    if (it == NULL)
        return NULL;

    void *elem = NULL;
    int ok = list_iter_remove(it, &elem);
    list_iter_destroy(it);

    return ok ? (Card *)elem : NULL;
}

const Card *player_get_card(Player p, unsigned index)
{
    if (p == NULL)
        return NULL;

    ListIter it = iter_at_index(p->hand, index);
    if (it == NULL)
        return NULL;

    void *elem = NULL;
    int ok = list_iter_get(it, &elem);
    list_iter_destroy(it);

    return ok ? (const Card *)elem : NULL;
}

void player_clear_hand(Player p)
{
    if (p == NULL)
        return;

    void *elem = NULL;
    while (list_remove_begin(p->hand, &elem))
    {
        card_destroy((Card *)elem);
    }
}

unsigned player_hand_size(Player p)
{
    if (p == NULL)
        return 0;
    return list_size(p->hand);
}

int player_has_cards(Player p)
{
    return p != NULL && !list_is_empty(p->hand);
}

unsigned player_score(Player p)
{
    if (p == NULL)
        return 0;
    return p->score;
}

void player_add_score(Player p, unsigned points)
{
    if (p == NULL)
        return;
    p->score += points;
}

void player_reset_score(Player p)
{
    if (p == NULL)
        return;
    p->score = 0;
}

unsigned player_bot_choose_card(Player bot, const Card *opponent_card)
{
    if (bot == NULL || !player_has_cards(bot))
        return 0;

    ListIter it = list_iter_begin(bot->hand);
    if (it == NULL)
        return 0;

    unsigned best_idx = 0;
    unsigned weakest_idx = 0;
    unsigned tie_idx = 0;
    int found_win = 0;
    int found_tie = 0;

    int best_win_strength = 100;
    int strongest_strength = -1;
    int weakest_strength = 100;

    unsigned idx = 0;
    void *elem = NULL;

    while (list_iter_is_valid(it))
    {
        if (list_iter_get(it, &elem) && elem != NULL)
        {
            const Card *c = (const Card *)elem;
            int s = card_strength(c);

            if (s < weakest_strength)
            {
                weakest_strength = s;
                weakest_idx = idx;
            }

            if (opponent_card == NULL)
            {
                /* Abrindo a vaza: joga a carta mais forte para pressionar. */
                if (s > strongest_strength)
                {
                    strongest_strength = s;
                    best_idx = idx;
                }
            }
            else
            {
                int cmp = card_compare(c, opponent_card);
                if (cmp > 0 && s < best_win_strength)
                {
                    /* Respondendo: menor carta suficiente para vencer. */
                    best_win_strength = s;
                    best_idx = idx;
                    found_win = 1;
                }
                else if (cmp == 0 && !found_tie)
                {
                    tie_idx = idx;
                    found_tie = 1;
                }
            }
        }
        idx++;
        list_iter_next(it);
    }

    list_iter_destroy(it);

    if (opponent_card == NULL)
        return best_idx;
    if (found_win)
        return best_idx;
    if (found_tie)
        return tie_idx;
    return weakest_idx;
}

int player_bot_wants_truco(Player bot, unsigned current_stake)
{
    if (bot == NULL || !player_has_cards(bot) || current_stake >= 12)
        return 0;

    unsigned manilhas = 0, strong = 0;
    int max_strength = -1;
    double avg_strength = 0.0;
    evaluate_hand(bot, &manilhas, &strong, &max_strength, &avg_strength);

    if (current_stake == 1)
    {
        return manilhas >= 1 || avg_strength >= 7.5 || strong >= 2;
    }
    if (current_stake == 3)
    {
        return manilhas >= 2 || (manilhas >= 1 && strong >= 2);
    }
    return manilhas >= 2 || (max_strength == 13 && strong >= 2);
}

TrucoDecision player_bot_respond_truco(Player bot, unsigned proposed_stake)
{
    if (bot == NULL || !player_has_cards(bot))
        return TRUCO_FOLD;

    unsigned manilhas = 0, strong = 0;
    int max_strength = -1;
    double avg_strength = 0.0;
    evaluate_hand(bot, &manilhas, &strong, &max_strength, &avg_strength);

    if (proposed_stake < 12 &&
        (manilhas >= 2 || (max_strength == 13 && strong >= 2)))
    {
        return TRUCO_RAISE;
    }

    if (proposed_stake <= 3)
    {
        return (manilhas >= 1 || strong >= 1 || avg_strength >= 6.0)
                   ? TRUCO_ACCEPT
                   : TRUCO_FOLD;
    }
    if (proposed_stake <= 6)
    {
        return (manilhas >= 1 || strong >= 2) ? TRUCO_ACCEPT : TRUCO_FOLD;
    }
    return (manilhas >= 1 && strong >= 2) ? TRUCO_ACCEPT : TRUCO_FOLD;
}
