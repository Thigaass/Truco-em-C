#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "card.h"
#include "deck.h"
#include "list.h"
#include "player.h"
#include "stack.h"

static int g_tests_run = 0;
static int g_tests_failed = 0;

#define TEST_ASSERT(cond)                                                     \
    do {                                                                      \
        if (!(cond)) {                                                        \
            fprintf(stderr, "FAIL: %s:%d: %s\n", __FILE__, __LINE__, #cond);  \
            return 0;                                                         \
        }                                                                     \
    } while (0)

#define RUN_TEST(fn)                                                          \
    do {                                                                      \
        g_tests_run++;                                                        \
        if (fn()) {                                                           \
            printf("  [PASS] %s\n", #fn);                                     \
        } else {                                                              \
            g_tests_failed++;                                                 \
            printf("  [FAIL] %s\n", #fn);                                     \
        }                                                                     \
    } while (0)

static int test_stack(void) {
    stack_destroy(NULL);
    TEST_ASSERT(stack_is_empty(NULL) == 1);
    TEST_ASSERT(stack_size(NULL) == 0);
    TEST_ASSERT(stack_push(NULL, (void *)1) == 0);

    Stack s = stack_create();
    TEST_ASSERT(s != NULL);
    TEST_ASSERT(stack_is_empty(s) == 1);
    TEST_ASSERT(stack_size(s) == 0);

    void *out = NULL;
    TEST_ASSERT(stack_pop(NULL, &out) == 0);
    TEST_ASSERT(stack_top(NULL, &out) == 0);
    TEST_ASSERT(stack_top(s, &out) == 0);
    TEST_ASSERT(stack_pop(s, &out) == 0);
    TEST_ASSERT(stack_top(s, NULL) == 0);

    /* NULL pode ser armazenado como elemento valido */
    TEST_ASSERT(stack_push(s, NULL) == 1);
    TEST_ASSERT(stack_size(s) == 1);
    out = (void *)1;
    TEST_ASSERT(stack_pop(s, NULL) == 0);
    TEST_ASSERT(stack_size(s) == 1);
    TEST_ASSERT(stack_top(s, &out) == 1 && out == NULL);
    out = (void *)1;
    TEST_ASSERT(stack_pop(s, &out) == 1 && out == NULL);
    TEST_ASSERT(stack_is_empty(s) == 1);

    int values[40];
    for (int i = 0; i < 40; i++) {
        values[i] = i * 10;
        TEST_ASSERT(stack_push(s, &values[i]) == 1);
        TEST_ASSERT(stack_size(s) == (unsigned)(i + 1));
    }
    TEST_ASSERT(stack_is_empty(s) == 0);

    for (int i = 39; i >= 0; i--) {
        TEST_ASSERT(stack_top(s, &out) == 1);
        TEST_ASSERT(*(int *)out == i * 10);
        out = NULL;
        TEST_ASSERT(stack_pop(s, &out) == 1);
        TEST_ASSERT(*(int *)out == i * 10);
        TEST_ASSERT(stack_size(s) == (unsigned)i);
    }

    /* Re-push apos encolhimento */
    for (int i = 0; i < 16; i++) {
        TEST_ASSERT(stack_push(s, &values[i]) == 1);
    }
    TEST_ASSERT(stack_size(s) == 16);
    for (int i = 15; i >= 0; i--) {
        TEST_ASSERT(stack_pop(s, &out) == 1 && *(int *)out == i * 10);
    }

    TEST_ASSERT(stack_is_empty(s) == 1);
    TEST_ASSERT(stack_pop(s, &out) == 0);

    stack_destroy(s);
    return 1;
}

static int test_list_and_iter(void) {
    list_destroy(NULL);
    list_iter_destroy(NULL);
    TEST_ASSERT(list_is_empty(NULL) == 1);
    TEST_ASSERT(list_size(NULL) == 0);
    TEST_ASSERT(list_insert_begin(NULL, NULL) == 0);
    TEST_ASSERT(list_insert_end(NULL, NULL) == 0);
    TEST_ASSERT(list_iter_begin(NULL) == NULL);
    TEST_ASSERT(list_iter_end(NULL) == NULL);

    List l = list_create();
    TEST_ASSERT(l != NULL);
    TEST_ASSERT(list_is_empty(l) == 1);
    TEST_ASSERT(list_size(l) == 0);

    void *out = NULL;
    TEST_ASSERT(list_front(l, &out) == 0);
    TEST_ASSERT(list_back(l, &out) == 0);
    TEST_ASSERT(list_remove_begin(l, &out) == 0);
    TEST_ASSERT(list_remove_end(l, &out) == 0);

    ListIter empty_it = list_iter_begin(l);
    TEST_ASSERT(empty_it != NULL);
    TEST_ASSERT(list_iter_is_valid(empty_it) == 0);
    TEST_ASSERT(list_iter_next(empty_it) == 0);
    TEST_ASSERT(list_iter_prev(empty_it) == 0);
    TEST_ASSERT(list_iter_get(empty_it, &out) == 0);
    TEST_ASSERT(list_iter_insert_before(empty_it, NULL) == 0);
    TEST_ASSERT(list_iter_insert_after(empty_it, NULL) == 0);
    TEST_ASSERT(list_iter_remove(empty_it, &out) == 0);
    list_iter_destroy(empty_it);

    int a = 1, b = 2, c = 3, d = 4, e = 5;
    TEST_ASSERT(list_insert_end(l, &b) == 1);   /* [2] */
    TEST_ASSERT(list_insert_begin(l, &a) == 1); /* [1, 2] */
    TEST_ASSERT(list_insert_end(l, &d) == 1);   /* [1, 2, 4] */
    TEST_ASSERT(list_size(l) == 3);

    TEST_ASSERT(list_front(l, &out) == 1 && *(int *)out == 1);
    TEST_ASSERT(list_back(l, &out) == 1 && *(int *)out == 4);

    /* Posiciona no segundo elemento (2) e insere 3 depois e 5 no fim */
    ListIter it = list_iter_begin(l);
    TEST_ASSERT(it != NULL && list_iter_is_valid(it));
    TEST_ASSERT(list_iter_next(it) == 1);
    TEST_ASSERT(list_iter_get(it, &out) == 1 && *(int *)out == 2);
    TEST_ASSERT(list_iter_insert_after(it, &c) == 1); /* [1, 2, 3, 4] */
    TEST_ASSERT(list_iter_next(it) == 1);
    TEST_ASSERT(list_iter_get(it, &out) == 1 && *(int *)out == 3);
    TEST_ASSERT(list_iter_next(it) == 1);
    TEST_ASSERT(list_iter_insert_after(it, &e) == 1); /* [1, 2, 3, 4, 5] */
    TEST_ASSERT(list_size(l) == 5);

    /* Recua para verificar ordem reversa */
    TEST_ASSERT(list_iter_prev(it) == 1);
    TEST_ASSERT(list_iter_get(it, &out) == 1 && *(int *)out == 3);

    /* Remove elemento intermediario (3) -> avanca para 4 */
    TEST_ASSERT(list_iter_remove(it, &out) == 1 && *(int *)out == 3);
    TEST_ASSERT(list_size(l) == 4);
    TEST_ASSERT(list_iter_is_valid(it) == 1);
    TEST_ASSERT(list_iter_get(it, &out) == 1 && *(int *)out == 4);

    /* Insere 3 de volta antes de 4 */
    TEST_ASSERT(list_iter_insert_before(it, &c) == 1); /* [1, 2, 3, 4, 5] */
    list_iter_destroy(it);

    /* Remove do inicio e do fim */
    TEST_ASSERT(list_remove_begin(l, &out) == 1 && *(int *)out == 1);
    TEST_ASSERT(list_remove_end(l, &out) == 1 && *(int *)out == 5);
    TEST_ASSERT(list_size(l) == 3); /* [2, 3, 4] */

    /* Remove ultimo elemento via list_iter_end e verifica invalidacao */
    ListIter end_it = list_iter_end(l);
    TEST_ASSERT(list_iter_get(end_it, &out) == 1 && *(int *)out == 4);
    TEST_ASSERT(list_iter_remove(end_it, &out) == 1 && *(int *)out == 4);
    TEST_ASSERT(list_iter_is_valid(end_it) == 0);
    list_iter_destroy(end_it);

    /* Limpa os 2 elementos restantes via iterador */
    it = list_iter_begin(l);
    TEST_ASSERT(list_iter_remove(it, &out) == 1 && *(int *)out == 2);
    TEST_ASSERT(list_iter_is_valid(it) == 1);
    TEST_ASSERT(list_iter_remove(it, &out) == 1 && *(int *)out == 3);
    TEST_ASSERT(list_iter_is_valid(it) == 0);
    TEST_ASSERT(list_is_empty(l) == 1);
    list_iter_destroy(it);

    /* Consultas com NULL, remocoes com element NULL e limites do iterador */
    TEST_ASSERT(list_insert_end(l, &b) == 1);
    TEST_ASSERT(list_front(l, NULL) == 0);
    TEST_ASSERT(list_back(l, NULL) == 0);

    it = list_iter_begin(l);
    TEST_ASSERT(list_iter_get(it, NULL) == 0);
    TEST_ASSERT(list_iter_insert_before(it, &a) == 1); /* [1, 2] */
    TEST_ASSERT(list_iter_insert_after(it, &c) == 1);  /* [1, 2, 3] */
    TEST_ASSERT(list_iter_prev(it) == 1 && list_iter_get(it, &out) == 1 && *(int *)out == 1);
    TEST_ASSERT(list_iter_prev(it) == 0 && list_iter_is_valid(it) == 0);
    list_iter_destroy(it);

    it = list_iter_end(l);
    TEST_ASSERT(list_iter_get(it, &out) == 1 && *(int *)out == 3);
    TEST_ASSERT(list_iter_next(it) == 0 && list_iter_is_valid(it) == 0);
    list_iter_destroy(it);

    it = list_iter_begin(l);
    TEST_ASSERT(list_iter_remove(it, NULL) == 1); /* remove 1 */
    list_iter_destroy(it);
    TEST_ASSERT(list_remove_begin(l, NULL) == 1); /* remove 2 */
    TEST_ASSERT(list_remove_end(l, NULL) == 1);   /* remove 3 */
    TEST_ASSERT(list_is_empty(l) == 1);

    list_destroy(l);
    return 1;
}

static int test_card(void) {
    TEST_ASSERT(card_create(RANK_COUNT, SUIT_CLUBS) == NULL);
    TEST_ASSERT(card_create(RANK_4, SUIT_COUNT) == NULL);
    card_destroy(NULL);

    Card *zap = card_create(RANK_4, SUIT_CLUBS);
    Card *copas = card_create(RANK_7, SUIT_HEARTS);
    Card *espadilha = card_create(RANK_A, SUIT_SPADES);
    Card *ouros = card_create(RANK_7, SUIT_DIAMONDS);
    Card *tres_paus = card_create(RANK_3, SUIT_CLUBS);
    Card *tres_ouros = card_create(RANK_3, SUIT_DIAMONDS);
    Card *quatro_ouros = card_create(RANK_4, SUIT_DIAMONDS);

    TEST_ASSERT(zap && copas && espadilha && ouros && tres_paus && tres_ouros && quatro_ouros);

    TEST_ASSERT(card_is_manilha(zap) == 1);
    TEST_ASSERT(card_is_manilha(copas) == 1);
    TEST_ASSERT(card_is_manilha(espadilha) == 1);
    TEST_ASSERT(card_is_manilha(ouros) == 1);
    TEST_ASSERT(card_is_manilha(tres_paus) == 0);
    TEST_ASSERT(card_is_manilha(quatro_ouros) == 0);
    TEST_ASSERT(card_is_manilha(NULL) == 0);

    TEST_ASSERT(card_strength(zap) == 13);
    TEST_ASSERT(card_strength(copas) == 12);
    TEST_ASSERT(card_strength(espadilha) == 11);
    TEST_ASSERT(card_strength(ouros) == 10);
    TEST_ASSERT(card_strength(tres_paus) == 9);
    TEST_ASSERT(card_strength(quatro_ouros) == 0);

    TEST_ASSERT(card_compare(zap, copas) > 0);
    TEST_ASSERT(card_compare(copas, espadilha) > 0);
    TEST_ASSERT(card_compare(espadilha, ouros) > 0);
    TEST_ASSERT(card_compare(ouros, tres_paus) > 0);
    TEST_ASSERT(card_compare(tres_paus, tres_ouros) == 0);
    TEST_ASSERT(card_compare(quatro_ouros, tres_ouros) < 0);

    Card *sete_espadas = card_create(RANK_7, SUIT_SPADES);
    Card *sete_paus = card_create(RANK_7, SUIT_CLUBS);
    Card *valete_copas = card_create(RANK_J, SUIT_HEARTS);
    TEST_ASSERT(sete_espadas && sete_paus && valete_copas);
    TEST_ASSERT(card_compare(sete_espadas, valete_copas) < 0);
    TEST_ASSERT(card_compare(sete_paus, valete_copas) < 0);
    TEST_ASSERT(card_compare(ouros, valete_copas) > 0);
    TEST_ASSERT(card_compare(copas, valete_copas) > 0);
    card_destroy(sete_espadas);
    card_destroy(sete_paus);
    card_destroy(valete_copas);

    char buf[16];
    TEST_ASSERT(card_to_string(zap, buf, sizeof(buf)) == 1);
    TEST_ASSERT(strlen(buf) > 0);
    TEST_ASSERT(card_to_string(zap, buf, 2) == 0);
    TEST_ASSERT(card_to_string(NULL, buf, sizeof(buf)) == 0);

    card_destroy(zap);
    card_destroy(copas);
    card_destroy(espadilha);
    card_destroy(ouros);
    card_destroy(tres_paus);
    card_destroy(tres_ouros);
    card_destroy(quatro_ouros);
    return 1;
}

static int verify_full_deck_uniqueness(Deck d) {
    int seen[SUIT_COUNT][RANK_COUNT];
    memset(seen, 0, sizeof(seen));

    TEST_ASSERT(deck_remaining(d) == DECK_FULL_SIZE);
    for (unsigned i = 0; i < DECK_FULL_SIZE; i++) {
        Card *c = deck_draw(d);
        TEST_ASSERT(c != NULL);
        TEST_ASSERT(c->suit >= 0 && c->suit < SUIT_COUNT);
        TEST_ASSERT(c->rank >= 0 && c->rank < RANK_COUNT);
        TEST_ASSERT(seen[c->suit][c->rank] == 0);
        seen[c->suit][c->rank] = 1;
        card_destroy(c);
    }
    TEST_ASSERT(deck_is_empty(d) == 1);
    TEST_ASSERT(deck_draw(d) == NULL);
    TEST_ASSERT(deck_peek(d) == NULL);
    return 1;
}

static int test_deck(void) {
    srand(42);
    deck_destroy(NULL);
    TEST_ASSERT(deck_remaining(NULL) == 0);
    TEST_ASSERT(deck_is_empty(NULL) == 1);

    Deck d = deck_create();
    TEST_ASSERT(d != NULL);
    TEST_ASSERT(deck_remaining(d) == DECK_FULL_SIZE);
    TEST_ASSERT(deck_is_empty(d) == 0);

    const Card *top = deck_peek(d);
    TEST_ASSERT(top != NULL);
    TEST_ASSERT(deck_remaining(d) == DECK_FULL_SIZE);

    Card *drawn = deck_draw(d);
    TEST_ASSERT(drawn != NULL);
    TEST_ASSERT(drawn == top);
    TEST_ASSERT(deck_remaining(d) == DECK_FULL_SIZE - 1);
    TEST_ASSERT(deck_return_card(d, drawn) == 1);
    TEST_ASSERT(deck_remaining(d) == DECK_FULL_SIZE);

    TEST_ASSERT(deck_shuffle(d) == 1);
    TEST_ASSERT(verify_full_deck_uniqueness(d) == 1);

    TEST_ASSERT(deck_reset(d) == 1);
    TEST_ASSERT(deck_shuffle(d) == 1);
    TEST_ASSERT(verify_full_deck_uniqueness(d) == 1);

    deck_destroy(d);
    return 1;
}

static int test_player(void) {
    TEST_ASSERT(player_create(NULL, PLAYER_HUMAN) == NULL);
    TEST_ASSERT(player_create("", PLAYER_HUMAN) == NULL);
    TEST_ASSERT(player_create("X", (PlayerType)99) == NULL);
    player_destroy(NULL);

    Player p = player_create("Thiago", PLAYER_HUMAN);
    TEST_ASSERT(p != NULL);
    TEST_ASSERT(strcmp(player_name(p), "Thiago") == 0);
    TEST_ASSERT(player_type(p) == PLAYER_HUMAN);
    TEST_ASSERT(player_score(p) == 0);
    TEST_ASSERT(player_has_cards(p) == 0);
    TEST_ASSERT(player_hand_size(p) == 0);

    player_add_score(p, 5);
    TEST_ASSERT(player_score(p) == 5);
    player_reset_score(p);
    TEST_ASSERT(player_score(p) == 0);

    Card *c1 = card_create(RANK_4, SUIT_DIAMONDS);
    Card *c2 = card_create(RANK_A, SUIT_SPADES);
    Card *c3 = card_create(RANK_7, SUIT_CLUBS);
    TEST_ASSERT(player_receive_card(p, c1) == 1);
    TEST_ASSERT(player_receive_card(p, c2) == 1);
    TEST_ASSERT(player_receive_card(p, c3) == 1);
    TEST_ASSERT(player_hand_size(p) == 3);
    TEST_ASSERT(player_has_cards(p) == 1);

    TEST_ASSERT(player_get_card(p, 1) == c2);
    TEST_ASSERT(player_get_card(p, 3) == NULL);

    Card *played = player_play_card(p, 1); /* remove do meio */
    TEST_ASSERT(played == c2);
    card_destroy(played);
    TEST_ASSERT(player_hand_size(p) == 2);
    TEST_ASSERT(player_get_card(p, 0) == c1);
    TEST_ASSERT(player_get_card(p, 1) == c3);
    TEST_ASSERT(player_play_card(p, 2) == NULL);

    player_clear_hand(p);
    TEST_ASSERT(player_hand_size(p) == 0);
    TEST_ASSERT(player_has_cards(p) == 0);

    /* Heuristica do bot */
    Player bot = player_create("Bot", PLAYER_BOT);
    TEST_ASSERT(bot != NULL);
    TEST_ASSERT(player_receive_card(bot, card_create(RANK_4, SUIT_DIAMONDS)) == 1); /* idx 0: forca 0 */
    TEST_ASSERT(player_receive_card(bot, card_create(RANK_K, SUIT_HEARTS)) == 1);   /* idx 1: forca 6 */
    TEST_ASSERT(player_receive_card(bot, card_create(RANK_4, SUIT_CLUBS)) == 1);    /* idx 2: zap (13) */

    /* Abrindo vaza: escolhe a mais forte (idx 2 = zap) */
    TEST_ASSERT(player_bot_choose_card(bot, NULL) == 2);

    /* Respondendo a carta J: menor carta suficiente para vencer e o K (idx 1) */
    Card *opp_j = card_create(RANK_J, SUIT_SPADES);
    TEST_ASSERT(player_bot_choose_card(bot, opp_j) == 1);
    card_destroy(opp_j);

    /* Respondendo ao 7 de Copas: apenas Zap (idx 2) vence */
    Card *opp_copas = card_create(RANK_7, SUIT_HEARTS);
    TEST_ASSERT(player_bot_choose_card(bot, opp_copas) == 2);
    card_destroy(opp_copas);

    /* Com Zap na mao, pede truco na aposta 1 e aceita ou aumenta */
    TEST_ASSERT(player_bot_wants_truco(bot, 1) == 1);
    TEST_ASSERT(player_bot_respond_truco(bot, 3) != TRUCO_FOLD);

    player_destroy(bot);
    player_destroy(p);
    return 1;
}

int main(void) {
    printf("Executando testes unitarios dos TADs...\n");
    RUN_TEST(test_stack);
    RUN_TEST(test_list_and_iter);
    RUN_TEST(test_card);
    RUN_TEST(test_deck);
    RUN_TEST(test_player);

    printf("Resumo test_adts: %d/%d passaram.\n",
           g_tests_run - g_tests_failed, g_tests_run);
    return g_tests_failed == 0 ? 0 : 1;
}
