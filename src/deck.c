#include <stdlib.h>
#include "deck.h"
#include "stack.h"

struct deck {
    Stack cards;
};

static void clear_cards(Stack s) {
    void *elem = NULL;
    while (stack_pop(s, &elem)) {
        card_destroy((Card *)elem);
    }
}

static int populate_cards(Stack s) {
    for (int suit = 0; suit < SUIT_COUNT; suit++) {
        for (int rank = 0; rank < RANK_COUNT; rank++) {
            Card *c = card_create((Rank)rank, (Suit)suit);
            if (c == NULL || !stack_push(s, c)) {
                card_destroy(c);
                clear_cards(s);
                return 0;
            }
        }
    }
    return 1;
}

Deck deck_create(void) {
    Deck d = malloc(sizeof *d);
    if (d == NULL) return NULL;

    d->cards = stack_create();
    if (d->cards == NULL) {
        free(d);
        return NULL;
    }

    if (!populate_cards(d->cards)) {
        stack_destroy(d->cards);
        free(d);
        return NULL;
    }

    return d;
}

void deck_destroy(Deck d) {
    if (d == NULL) return;

    clear_cards(d->cards);
    stack_destroy(d->cards);
    free(d);
}

int deck_reset(Deck d) {
    if (d == NULL) return 0;

    clear_cards(d->cards);
    return populate_cards(d->cards);
}

int deck_shuffle(Deck d) {
    if (d == NULL) return 0;

    unsigned n = stack_size(d->cards);
    if (n <= 1) return 1;

    Card **arr = malloc(n * sizeof *arr);
    if (arr == NULL) return 0;

    unsigned count = 0;
    void *elem = NULL;
    while (count < n && stack_pop(d->cards, &elem)) {
        arr[count++] = (Card *)elem;
    }

    for (unsigned i = count - 1; i > 0; i--) {
        unsigned j = (unsigned)rand() % (i + 1);
        Card *tmp = arr[i];
        arr[i] = arr[j];
        arr[j] = tmp;
    }

    for (unsigned i = 0; i < count; i++) {
        if (!stack_push(d->cards, arr[i])) {
            for (unsigned k = i; k < count; k++) {
                card_destroy(arr[k]);
            }
            clear_cards(d->cards);
            free(arr);
            return 0;
        }
    }

    free(arr);
    return 1;
}

Card *deck_draw(Deck d) {
    void *elem = NULL;
    if (d == NULL || !stack_pop(d->cards, &elem)) {
        return NULL;
    }
    return (Card *)elem;
}

const Card *deck_peek(Deck d) {
    void *elem = NULL;
    if (d == NULL || !stack_top(d->cards, &elem)) {
        return NULL;
    }
    return (const Card *)elem;
}

int deck_return_card(Deck d, Card *card) {
    if (d == NULL || card == NULL) return 0;
    return stack_push(d->cards, card);
}

unsigned deck_remaining(Deck d) {
    if (d == NULL) return 0;
    return stack_size(d->cards);
}

int deck_is_empty(Deck d) {
    return d == NULL || stack_is_empty(d->cards);
}
