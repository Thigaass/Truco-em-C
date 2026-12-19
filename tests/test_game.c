#include <stdio.h>
#include <stdlib.h>

#include "bot_ai.h"
#include "card.h"
#include "game.h"
#include "player.h"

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

static int setup_fixed_hand(Game g,
                            Rank hr0, Suit hs0, Rank hr1, Suit hs1, Rank hr2, Suit hs2,
                            Rank br0, Suit bs0, Rank br1, Suit bs1, Rank br2, Suit bs2) {
    if (!game_deal_cards(g)) {
        return 0;
    }

    Player human = game_player(g, PLAYER_HUMAN);
    Player bot = game_player(g, PLAYER_BOT);
    player_clear_hand(human);
    player_clear_hand(bot);

    Card *hcards[3] = {
        card_create(hr0, hs0),
        card_create(hr1, hs1),
        card_create(hr2, hs2)
    };
    Card *bcards[3] = {
        card_create(br0, bs0),
        card_create(br1, bs1),
        card_create(br2, bs2)
    };

    for (int i = 0; i < 3; i++) {
        if (hcards[i] == NULL || !player_receive_card(human, hcards[i])) {
            card_destroy(hcards[i]);
            return 0;
        }
        if (bcards[i] == NULL || !player_receive_card(bot, bcards[i])) {
            card_destroy(bcards[i]);
            return 0;
        }
    }
    return 1;
}

static int play_trick_human_first(Game g, unsigned h_idx, unsigned b_idx,
                                  GameResult expected_round) {
    TEST_ASSERT(game_current_turn(g) == PLAYER_HUMAN);
    TEST_ASSERT(game_play_card(g, h_idx) == 1);
    TEST_ASSERT(game_table_size(g) == 1);
    TEST_ASSERT(game_current_turn(g) == PLAYER_BOT);
    TEST_ASSERT(game_play_card(g, b_idx) == 1);
    TEST_ASSERT(game_table_size(g) == 2);
    TEST_ASSERT(game_resolve_round(g) == expected_round);
    TEST_ASSERT(game_table_size(g) == 0);
    return 1;
}

static int play_trick_bot_first(Game g, unsigned b_idx, unsigned h_idx,
                                GameResult expected_round) {
    TEST_ASSERT(game_current_turn(g) == PLAYER_BOT);
    TEST_ASSERT(game_play_card(g, b_idx) == 1);
    TEST_ASSERT(game_table_size(g) == 1);
    TEST_ASSERT(game_current_turn(g) == PLAYER_HUMAN);
    TEST_ASSERT(game_play_card(g, h_idx) == 1);
    TEST_ASSERT(game_table_size(g) == 2);
    TEST_ASSERT(game_resolve_round(g) == expected_round);
    TEST_ASSERT(game_table_size(g) == 0);
    return 1;
}

static int test_game_lifecycle_and_reset(void) {
    srand(1);
    game_destroy(NULL);
    TEST_ASSERT(game_create(NULL) == NULL);
    TEST_ASSERT(game_create("") == NULL);

    Game g = game_create("Jogador");
    TEST_ASSERT(g != NULL);
    TEST_ASSERT(game_is_hand_over(g) == 1);
    TEST_ASSERT(game_is_over(g) == 0);
    TEST_ASSERT(game_match_winner(g) == GAME_PENDING);
    TEST_ASSERT(game_table_size(g) == 0);
    TEST_ASSERT(game_history_size(g) == 0);

    TEST_ASSERT(game_deal_cards(g) == 1);
    TEST_ASSERT(game_is_hand_over(g) == 0);
    TEST_ASSERT(game_deal_cards(g) == 0); /* Nao pode redistribuir com mao em aberto */
    TEST_ASSERT(player_hand_size(game_player(g, PLAYER_HUMAN)) == GAME_HAND_SIZE);
    TEST_ASSERT(player_hand_size(game_player(g, PLAYER_BOT)) == GAME_HAND_SIZE);

    TEST_ASSERT(game_play_card(g, 0) == 1);
    TEST_ASSERT(game_table_size(g) == 1);
    TEST_ASSERT(game_history_size(g) == 1);

    game_reset(g);
    TEST_ASSERT(game_is_hand_over(g) == 1);
    TEST_ASSERT(game_table_size(g) == 0);
    TEST_ASSERT(game_history_size(g) == 0);
    TEST_ASSERT(player_score(game_player(g, PLAYER_HUMAN)) == 0);
    TEST_ASSERT(player_score(game_player(g, PLAYER_BOT)) == 0);
    TEST_ASSERT(player_hand_size(game_player(g, PLAYER_HUMAN)) == 0);

    game_destroy(g);
    return 1;
}

static int test_game_alternating_starter(void) {
    srand(2);
    Game g = game_create("Jogador");
    TEST_ASSERT(g != NULL);

    TEST_ASSERT(game_deal_cards(g) == 1);
    TEST_ASSERT(game_current_turn(g) == PLAYER_HUMAN);
    TEST_ASSERT(game_request_truco(g, PLAYER_HUMAN) == 1);
    TEST_ASSERT(game_respond_truco(g, TRUCO_FOLD) == 1);

    TEST_ASSERT(game_deal_cards(g) == 1);
    TEST_ASSERT(game_current_turn(g) == PLAYER_BOT);
    TEST_ASSERT(game_request_truco(g, PLAYER_BOT) == 1);
    TEST_ASSERT(game_respond_truco(g, TRUCO_FOLD) == 1);

    TEST_ASSERT(game_deal_cards(g) == 1);
    TEST_ASSERT(game_current_turn(g) == PLAYER_HUMAN);

    game_destroy(g);
    return 1;
}

static int test_game_hand_tie_rules(void) {
    srand(3);
    Game g = game_create("Jogador");
    TEST_ASSERT(g != NULL);

    /* 1) Vitoria direta 2-0 do humano */
    TEST_ASSERT(setup_fixed_hand(g,
                                 RANK_4, SUIT_CLUBS, RANK_7, SUIT_HEARTS, RANK_4, SUIT_DIAMONDS,
                                 RANK_4, SUIT_SPADES, RANK_5, SUIT_DIAMONDS, RANK_6, SUIT_DIAMONDS));
    TEST_ASSERT(play_trick_human_first(g, 0, 0, GAME_HUMAN_WIN));
    TEST_ASSERT(game_resolve_hand(g) == GAME_PENDING);
    TEST_ASSERT(play_trick_human_first(g, 0, 0, GAME_HUMAN_WIN));
    TEST_ASSERT(game_resolve_hand(g) == GAME_HUMAN_WIN);
    TEST_ASSERT(game_is_hand_over(g) == 1);
    TEST_ASSERT(player_score(game_player(g, PLAYER_HUMAN)) == 1);

    /* 2) Empate na 1a vaza, vitoria do humano na 2a (comeca o Bot na mao 2) */
    game_reset(g);
    TEST_ASSERT(setup_fixed_hand(g,
                                 RANK_3, SUIT_DIAMONDS, RANK_4, SUIT_CLUBS, RANK_4, SUIT_DIAMONDS,
                                 RANK_3, SUIT_CLUBS, RANK_5, SUIT_DIAMONDS, RANK_6, SUIT_DIAMONDS));
    TEST_ASSERT(game_deal_cards(g) == 0); /* mao aberta */
    /* Na mao 1 apos reset, comeca PLAYER_HUMAN */
    TEST_ASSERT(play_trick_human_first(g, 0, 0, GAME_DRAW));
    TEST_ASSERT(game_resolve_hand(g) == GAME_PENDING);
    TEST_ASSERT(play_trick_human_first(g, 0, 0, GAME_HUMAN_WIN));
    TEST_ASSERT(game_resolve_hand(g) == GAME_HUMAN_WIN);
    TEST_ASSERT(player_score(game_player(g, PLAYER_HUMAN)) == 1);

    /* 3) Humano ganha 1a, empate na 2a -> humano vence imediatamente (mao 2: Bot abre) */
    TEST_ASSERT(setup_fixed_hand(g,
                                 RANK_4, SUIT_CLUBS, RANK_A, SUIT_CLUBS, RANK_4, SUIT_DIAMONDS,
                                 RANK_5, SUIT_DIAMONDS, RANK_A, SUIT_HEARTS, RANK_6, SUIT_DIAMONDS));
    TEST_ASSERT(play_trick_bot_first(g, 0, 0, GAME_HUMAN_WIN));
    TEST_ASSERT(game_resolve_hand(g) == GAME_PENDING);
    /* Humano ganhou a 1a, entao abre a 2a */
    TEST_ASSERT(play_trick_human_first(g, 0, 0, GAME_DRAW));
    TEST_ASSERT(game_resolve_hand(g) == GAME_HUMAN_WIN);
    TEST_ASSERT(player_score(game_player(g, PLAYER_HUMAN)) == 2);

    /* 4) Humano ganha 1a, Bot ganha 2a, empate na 3a -> vencedor da 1a (Humano) vence */
    game_reset(g);
    TEST_ASSERT(setup_fixed_hand(g,
                                 RANK_4, SUIT_CLUBS, RANK_5, SUIT_DIAMONDS, RANK_K, SUIT_CLUBS,
                                 RANK_4, SUIT_HEARTS, RANK_3, SUIT_CLUBS, RANK_K, SUIT_HEARTS));
    TEST_ASSERT(play_trick_human_first(g, 0, 0, GAME_HUMAN_WIN));
    TEST_ASSERT(game_resolve_hand(g) == GAME_PENDING);
    TEST_ASSERT(play_trick_human_first(g, 0, 0, GAME_BOT_WIN));
    TEST_ASSERT(game_resolve_hand(g) == GAME_PENDING);
    /* Bot ganhou a 2a, entao Bot abre a 3a */
    TEST_ASSERT(play_trick_bot_first(g, 0, 0, GAME_DRAW));
    TEST_ASSERT(game_resolve_hand(g) == GAME_HUMAN_WIN);
    TEST_ASSERT(player_score(game_player(g, PLAYER_HUMAN)) == 1);

    /* 5) Empate triplo -> GAME_DRAW e 0 pontos */
    game_reset(g);
    TEST_ASSERT(setup_fixed_hand(g,
                                 RANK_3, SUIT_DIAMONDS, RANK_2, SUIT_DIAMONDS, RANK_A, SUIT_CLUBS,
                                 RANK_3, SUIT_CLUBS, RANK_2, SUIT_CLUBS, RANK_A, SUIT_HEARTS));
    TEST_ASSERT(play_trick_human_first(g, 0, 0, GAME_DRAW));
    TEST_ASSERT(game_resolve_hand(g) == GAME_PENDING);
    TEST_ASSERT(play_trick_human_first(g, 0, 0, GAME_DRAW));
    TEST_ASSERT(game_resolve_hand(g) == GAME_PENDING);
    TEST_ASSERT(play_trick_human_first(g, 0, 0, GAME_DRAW));
    TEST_ASSERT(game_resolve_hand(g) == GAME_DRAW);
    TEST_ASSERT(game_is_hand_over(g) == 1);
    TEST_ASSERT(player_score(game_player(g, PLAYER_HUMAN)) == 0);
    TEST_ASSERT(player_score(game_player(g, PLAYER_BOT)) == 0);

    game_destroy(g);
    return 1;
}

static int test_game_truco_escalation(void) {
    srand(4);
    Game g = game_create("Jogador");
    TEST_ASSERT(g != NULL);

    TEST_ASSERT(game_next_stake(1) == 3);
    TEST_ASSERT(game_next_stake(3) == 6);
    TEST_ASSERT(game_next_stake(6) == 9);
    TEST_ASSERT(game_next_stake(9) == 12);
    TEST_ASSERT(game_next_stake(12) == 0);

    /* Escalada 1 -> 3 -> 6 -> 9 -> 12 */
    TEST_ASSERT(game_deal_cards(g) == 1);
    TEST_ASSERT(game_can_request_truco(g, PLAYER_HUMAN) == 1);
    TEST_ASSERT(game_request_truco(g, PLAYER_HUMAN) == 1);
    TEST_ASSERT(game_has_pending_truco(g) == 1);
    TEST_ASSERT(game_pending_stake(g) == 3);
    TEST_ASSERT(game_play_card(g, 0) == 0); /* Bloqueado enquanto Truco pendente */

    TEST_ASSERT(game_respond_truco(g, TRUCO_RAISE) == 1); /* Bot pede 6 */
    TEST_ASSERT(game_stake(g) == 3);
    TEST_ASSERT(game_pending_stake(g) == 6);
    TEST_ASSERT(game_truco_requester(g) == PLAYER_BOT);

    TEST_ASSERT(game_respond_truco(g, TRUCO_RAISE) == 1); /* Humano pede 9 */
    TEST_ASSERT(game_stake(g) == 6);
    TEST_ASSERT(game_pending_stake(g) == 9);
    TEST_ASSERT(game_truco_requester(g) == PLAYER_HUMAN);

    TEST_ASSERT(game_respond_truco(g, TRUCO_RAISE) == 1); /* Bot pede 12 */
    TEST_ASSERT(game_stake(g) == 9);
    TEST_ASSERT(game_pending_stake(g) == 12);

    TEST_ASSERT(game_respond_truco(g, TRUCO_RAISE) == 0); /* Nao pode passar de 12 */
    TEST_ASSERT(game_respond_truco(g, TRUCO_ACCEPT) == 1);
    TEST_ASSERT(game_stake(g) == 12);
    TEST_ASSERT(game_has_pending_truco(g) == 0);
    TEST_ASSERT(game_can_request_truco(g, PLAYER_HUMAN) == 0);
    TEST_ASSERT(game_can_request_truco(g, PLAYER_BOT) == 0);

    /* Bloqueio de aumento consecutivo pelo mesmo jogador + fold concede aposta aceita anterior */
    game_reset(g);
    TEST_ASSERT(game_deal_cards(g) == 1);
    TEST_ASSERT(game_request_truco(g, PLAYER_HUMAN) == 1);
    TEST_ASSERT(game_respond_truco(g, TRUCO_ACCEPT) == 1);
    TEST_ASSERT(game_stake(g) == 3);
    TEST_ASSERT(game_can_request_truco(g, PLAYER_HUMAN) == 0);
    TEST_ASSERT(game_can_request_truco(g, PLAYER_BOT) == 1);

    TEST_ASSERT(game_request_truco(g, PLAYER_BOT) == 1); /* Bot pede 6 */
    TEST_ASSERT(game_respond_truco(g, TRUCO_FOLD) == 1); /* Humano corre -> Bot ganha 3 */
    TEST_ASSERT(game_is_hand_over(g) == 1);
    TEST_ASSERT(game_hand_winner(g) == GAME_BOT_WIN);
    TEST_ASSERT(player_score(game_player(g, PLAYER_BOT)) == 3);

    game_destroy(g);
    return 1;
}

static int test_game_mao_de_11_and_ferro(void) {
    srand(5);
    Game g = game_create("Jogador");
    TEST_ASSERT(g != NULL);

    /* Humano com 11 pontos -> Mao de 11 */
    player_add_score(game_player(g, PLAYER_HUMAN), 11);
    TEST_ASSERT(game_deal_cards(g) == 1);
    TEST_ASSERT(game_hand_mode(g) == HAND_MAO_DE_11);
    TEST_ASSERT(game_is_mao_de_11_pending(g) == 1);
    TEST_ASSERT(game_mao_de_11_player(g) == PLAYER_HUMAN);
    TEST_ASSERT(game_play_card(g, 0) == 0); /* Bloqueado antes da decisao */

    /* Correr na mao de 11 concede 1 ponto ao oponente */
    TEST_ASSERT(game_respond_mao_de_11(g, 0) == 1);
    TEST_ASSERT(game_is_hand_over(g) == 1);
    TEST_ASSERT(game_hand_winner(g) == GAME_BOT_WIN);
    TEST_ASSERT(player_score(game_player(g, PLAYER_BOT)) == 1);

    /* Reset e testa aceitar mao de 11 (vale 3, sem Truco) */
    game_reset(g);
    player_add_score(game_player(g, PLAYER_HUMAN), 11);
    TEST_ASSERT(setup_fixed_hand(g,
                                 RANK_4, SUIT_CLUBS, RANK_7, SUIT_HEARTS, RANK_4, SUIT_DIAMONDS,
                                 RANK_4, SUIT_SPADES, RANK_5, SUIT_DIAMONDS, RANK_6, SUIT_DIAMONDS));
    TEST_ASSERT(game_is_mao_de_11_pending(g) == 1);
    TEST_ASSERT(game_respond_mao_de_11(g, 1) == 1);
    TEST_ASSERT(game_is_mao_de_11_pending(g) == 0);
    TEST_ASSERT(game_stake(g) == 3);
    TEST_ASSERT(game_can_request_truco(g, PLAYER_HUMAN) == 0);
    TEST_ASSERT(game_can_request_truco(g, PLAYER_BOT) == 0);

    TEST_ASSERT(play_trick_human_first(g, 0, 0, GAME_HUMAN_WIN));
    TEST_ASSERT(play_trick_human_first(g, 0, 0, GAME_HUMAN_WIN));
    TEST_ASSERT(game_resolve_hand(g) == GAME_HUMAN_WIN);
    TEST_ASSERT(player_score(game_player(g, PLAYER_HUMAN)) == GAME_WINNING_SCORE);
    TEST_ASSERT(game_is_over(g) == 1);
    TEST_ASSERT(game_match_winner(g) == GAME_HUMAN_WIN);

    /* Ambos com 11 pontos -> Mao de Ferro */
    game_reset(g);
    player_add_score(game_player(g, PLAYER_HUMAN), 11);
    player_add_score(game_player(g, PLAYER_BOT), 11);
    TEST_ASSERT(game_deal_cards(g) == 1);
    TEST_ASSERT(game_hand_mode(g) == HAND_MAO_DE_FERRO);
    TEST_ASSERT(game_is_mao_de_11_pending(g) == 0);
    TEST_ASSERT(game_stake(g) == 1);
    TEST_ASSERT(game_can_request_truco(g, PLAYER_HUMAN) == 0);
    TEST_ASSERT(game_can_request_truco(g, PLAYER_BOT) == 0);

    game_destroy(g);
    return 1;
}

static int test_game_history_and_bot_play(void) {
    srand(6);
    Game g = game_create("Jogador");
    TEST_ASSERT(g != NULL);

    TEST_ASSERT(setup_fixed_hand(g,
                                 RANK_4, SUIT_CLUBS, RANK_5, SUIT_DIAMONDS, RANK_6, SUIT_DIAMONDS,
                                 RANK_4, SUIT_SPADES, RANK_3, SUIT_CLUBS, RANK_7, SUIT_HEARTS));

    PlayerType owner = PLAYER_BOT;
    TEST_ASSERT(game_play_card(g, 0) == 1); /* Humano joga 4 de Paus (vaza 1) */
    const Card *tc0 = game_table_card(g, 0, &owner);
    TEST_ASSERT(tc0 != NULL && owner == PLAYER_HUMAN);
    TEST_ASSERT(tc0->rank == RANK_4 && tc0->suit == SUIT_CLUBS);

    Card bot_played;
    TEST_ASSERT(game_play_bot_card(g, &bot_played) == 1); /* Bot joga na vaza 1 */
    const Card *tc1 = game_table_card(g, 1, &owner);
    TEST_ASSERT(tc1 != NULL && owner == PLAYER_BOT);
    TEST_ASSERT(tc1->rank == bot_played.rank && tc1->suit == bot_played.suit);

    TEST_ASSERT(game_resolve_round(g) == GAME_HUMAN_WIN);
    TEST_ASSERT(game_play_card(g, 0) == 1); /* Humano joga 5 de Ouros (vaza 2) */

    TEST_ASSERT(game_history_size(g) == 3);

    GameHistoryEntry entries[2];
    unsigned got = game_get_recent_history(g, entries, 2);
    TEST_ASSERT(got == 2);
    TEST_ASSERT(game_history_size(g) == 3); /* Nao-destrutivo */

    /* Mais recente primeiro: vaza 2 humano (5 de Ouros), depois vaza 1 bot */
    TEST_ASSERT(entries[0].player == PLAYER_HUMAN);
    TEST_ASSERT(entries[0].trick == 2);
    TEST_ASSERT(entries[0].card.rank == RANK_5 && entries[0].card.suit == SUIT_DIAMONDS);
    TEST_ASSERT(entries[1].player == PLAYER_BOT);
    TEST_ASSERT(entries[1].trick == 1);
    TEST_ASSERT(entries[1].card.rank == bot_played.rank && entries[1].card.suit == bot_played.suit);

    game_reset(g);
    TEST_ASSERT(game_history_size(g) == 0);
    game_destroy(g);
    return 1;
}

static int test_bot_ai_integration(void) {
    srand(7);
    Game g = game_create("Jogador");
    TEST_ASSERT(g != NULL);

    /* Bot com Zap (4 de Paus) e 7 de Copas: vitoria garantida -> responde TRUCO_RAISE */
    TEST_ASSERT(setup_fixed_hand(g,
                                 RANK_4, SUIT_DIAMONDS, RANK_5, SUIT_DIAMONDS, RANK_6, SUIT_DIAMONDS,
                                 RANK_4, SUIT_CLUBS, RANK_7, SUIT_HEARTS, RANK_5, SUIT_SPADES));
    TEST_ASSERT(game_request_truco(g, PLAYER_HUMAN) == 1);
    TEST_ASSERT(game_bot_respond_truco(g) == TRUCO_RAISE);
    TEST_ASSERT(game_respond_truco(g, TRUCO_ACCEPT) == 1);
    TEST_ASSERT(game_play_card(g, 0) == 1);     /* Humano joga 4 de Ouros */
    TEST_ASSERT(game_play_bot_card(g, NULL) == 1); /* Bot vence a 1a vaza */
    TEST_ASSERT(game_resolve_round(g) == GAME_BOT_WIN);
    TEST_ASSERT(game_bot_wants_truco(g) == 1); /* Na vaza 2 com vitoria garantida, pede 100% */

    /* Mao de ferro: bot joga normalmente sem quebrar nem vazar estado */
    game_reset(g);
    player_add_score(game_player(g, PLAYER_HUMAN), 11);
    player_add_score(game_player(g, PLAYER_BOT), 11);
    TEST_ASSERT(game_deal_cards(g) == 1);
    TEST_ASSERT(game_hand_mode(g) == HAND_MAO_DE_FERRO);
    TEST_ASSERT(game_bot_wants_truco(g) == 0);
    TEST_ASSERT(game_play_card(g, 0) == 1);
    Card bot_ferro;
    TEST_ASSERT(game_play_bot_card(g, &bot_ferro) == 1);
    TEST_ASSERT(game_resolve_round(g) != GAME_ERROR);

    /* Memoria de blefe e derrota imediata no modulo BotAI */
    BotAI ai = bot_ai_create();
    TEST_ASSERT(ai != NULL);
    bot_ai_start_new_hand(ai);
    bot_ai_register_player_truco(ai);
    bot_ai_register_player_card(ai, 3);
    bot_ai_register_hand_end(ai, 0, 0);

    BotAIState st = {
        .trick_index = 1,
        .cards_on_table = 1,
        .human_started_trick = 1,
        .table_card_value = 10,
        .bot_table_card_value = 0,
        .human_tricks = 1,
        .bot_tricks = 0,
        .draw_tricks = 0,
        .first_trick_winner = 1,
        .human_score = 0,
        .bot_score = 0,
        .current_stake = 3,
        .truco_level = 1,
        .last_truco_caller = 1
    };
    int weak_bot[2] = {1, 2};
    TEST_ASSERT(bot_ai_evaluate_hand(ai, weak_bot, 2, &st) <= 0.03f);
    TEST_ASSERT(bot_ai_decide_truco_response(ai, weak_bot, 2, &st, 2) == TRUCO_FOLD);
    bot_ai_destroy(ai);

    game_destroy(g);
    return 1;
}

static int set_seat_hand(Game g, unsigned seat,
                         Rank r0, Suit s0, Rank r1, Suit s1, Rank r2, Suit s2) {
    Player p = game_player_at(g, seat);
    if (p == NULL) {
        return 0;
    }
    player_clear_hand(p);
    Card *cards[3] = {
        card_create(r0, s0),
        card_create(r1, s1),
        card_create(r2, s2)
    };
    for (int i = 0; i < 3; i++) {
        if (cards[i] == NULL || !player_receive_card(p, cards[i])) {
            card_destroy(cards[i]);
            return 0;
        }
    }
    return 1;
}

static int test_game_4p_lifecycle_and_rotation(void) {
    srand(10);
    TEST_ASSERT(game_create_with_mode("Jogador", (GameMode)3) == NULL);

    Game g = game_create_with_mode("Jogador", GAME_MODE_4P);
    TEST_ASSERT(g != NULL);
    TEST_ASSERT(game_mode(g) == GAME_MODE_4P);
    TEST_ASSERT(game_num_players(g) == 4);
    TEST_ASSERT(game_player_team(g, 0) == 0);
    TEST_ASSERT(game_player_team(g, 1) == 1);
    TEST_ASSERT(game_player_team(g, 2) == 0);
    TEST_ASSERT(game_player_team(g, 3) == 1);
    TEST_ASSERT(game_is_seat_human(g, 0) == 1);
    TEST_ASSERT(game_is_seat_human(g, 1) == 0);
    TEST_ASSERT(game_is_seat_human(g, 2) == 0);
    TEST_ASSERT(game_is_seat_human(g, 3) == 0);

    /* Rotacao de quem abre a mao: 0 -> 1 -> 2 -> 3 -> 0 */
    unsigned expected_starters[5] = {0, 1, 2, 3, 0};
    for (unsigned h = 0; h < 5; h++) {
        TEST_ASSERT(game_deal_cards(g) == 1);
        TEST_ASSERT(game_current_seat(g) == expected_starters[h]);
        for (unsigned s = 0; s < 4; s++) {
            TEST_ASSERT(player_hand_size(game_player_at(g, s)) == GAME_HAND_SIZE);
        }
        PlayerType req_team = (game_player_team(g, expected_starters[h]) == 0)
                                  ? PLAYER_HUMAN : PLAYER_BOT;
        TEST_ASSERT(game_request_truco(g, req_team) == 1);
        TEST_ASSERT(game_respond_truco(g, TRUCO_FOLD) == 1);
    }

    /* Historico registra a cadeira exata */
    game_reset(g);
    TEST_ASSERT(game_deal_cards(g) == 1);
    TEST_ASSERT(game_current_seat(g) == 0);
    TEST_ASSERT(game_play_card(g, 0) == 1);
    TEST_ASSERT(game_current_seat(g) == 1);
    TEST_ASSERT(game_play_card(g, 0) == 1);
    TEST_ASSERT(game_current_seat(g) == 2);
    TEST_ASSERT(game_play_card(g, 0) == 1);
    TEST_ASSERT(game_current_seat(g) == 3);
    TEST_ASSERT(game_play_card(g, 0) == 1);
    TEST_ASSERT(game_table_size(g) == 4);

    GameHistoryEntry entries[4];
    TEST_ASSERT(game_get_recent_history(g, entries, 4) == 4);
    TEST_ASSERT(entries[0].seat == 3);
    TEST_ASSERT(entries[1].seat == 2);
    TEST_ASSERT(entries[2].seat == 1);
    TEST_ASSERT(entries[3].seat == 0);

    unsigned owner_seat = 99;
    TEST_ASSERT(game_table_card_at(g, 2, &owner_seat) != NULL);
    TEST_ASSERT(owner_seat == 2);

    game_destroy(g);
    return 1;
}

static int test_game_4p_tricks_and_ties(void) {
    srand(11);
    Game g = game_create_with_mode("Jogador", GAME_MODE_4P);
    TEST_ASSERT(g != NULL);
    TEST_ASSERT(game_deal_cards(g) == 1);

    /* Vaza 1: empate entre parceiros (seat 0 e seat 2 com 3) -> vitoria da Dupla 1, nao empate!
     * Vaza 2: empate entre adversarios (seat 0 com A e seat 1 com A) -> GAME_DRAW, abre quem iniciou a vaza
     * Como Dupla 1 venceu a 1a e empatou a 2a -> Dupla 1 vence a mao! */
    TEST_ASSERT(set_seat_hand(g, 0, RANK_3, SUIT_CLUBS,    RANK_A, SUIT_CLUBS,    RANK_4, SUIT_DIAMONDS));
    TEST_ASSERT(set_seat_hand(g, 1, RANK_5, SUIT_DIAMONDS, RANK_A, SUIT_HEARTS,   RANK_4, SUIT_HEARTS));
    TEST_ASSERT(set_seat_hand(g, 2, RANK_3, SUIT_HEARTS,   RANK_6, SUIT_SPADES,   RANK_4, SUIT_SPADES));
    TEST_ASSERT(set_seat_hand(g, 3, RANK_7, SUIT_SPADES,   RANK_5, SUIT_SPADES,   RANK_5, SUIT_CLUBS));

    TEST_ASSERT(game_play_card(g, 0) == 1); /* seat 0: 3C */
    TEST_ASSERT(game_play_card(g, 0) == 1); /* seat 1: 5D */
    TEST_ASSERT(game_play_card(g, 0) == 1); /* seat 2: 3H */
    TEST_ASSERT(game_play_card(g, 0) == 1); /* seat 3: 7S */
    TEST_ASSERT(game_resolve_round(g) == GAME_HUMAN_WIN);
    TEST_ASSERT(game_current_seat(g) == 0);
    TEST_ASSERT(game_resolve_hand(g) == GAME_PENDING);

    TEST_ASSERT(game_play_card(g, 0) == 1); /* seat 0: AC */
    TEST_ASSERT(game_play_card(g, 0) == 1); /* seat 1: AH */
    TEST_ASSERT(game_play_card(g, 0) == 1); /* seat 2: 6S */
    TEST_ASSERT(game_play_card(g, 0) == 1); /* seat 3: 5S */
    TEST_ASSERT(game_resolve_round(g) == GAME_DRAW);
    TEST_ASSERT(game_current_seat(g) == 0);
    TEST_ASSERT(game_resolve_hand(g) == GAME_HUMAN_WIN);
    TEST_ASSERT(game_team_score(g, 0) == 1);
    TEST_ASSERT(player_score(game_player_at(g, 0)) == 1);
    TEST_ASSERT(player_score(game_player_at(g, 2)) == 1);
    TEST_ASSERT(game_team_score(g, 1) == 0);

    /* Testa que cadeira vencedora (seat 3, Bot 2) abre a proxima vaza */
    TEST_ASSERT(game_deal_cards(g) == 1); /* seat 1 abre mao 2 */
    TEST_ASSERT(game_current_seat(g) == 1);
    TEST_ASSERT(set_seat_hand(g, 0, RANK_4, SUIT_DIAMONDS, RANK_5, SUIT_DIAMONDS, RANK_6, SUIT_DIAMONDS));
    TEST_ASSERT(set_seat_hand(g, 1, RANK_5, SUIT_HEARTS,   RANK_6, SUIT_HEARTS,   RANK_7, SUIT_SPADES));
    TEST_ASSERT(set_seat_hand(g, 2, RANK_4, SUIT_HEARTS,   RANK_5, SUIT_SPADES,   RANK_6, SUIT_SPADES));
    TEST_ASSERT(set_seat_hand(g, 3, RANK_4, SUIT_CLUBS,    RANK_7, SUIT_HEARTS,   RANK_A, SUIT_SPADES));

    TEST_ASSERT(game_play_card(g, 0) == 1); /* seat 1 */
    TEST_ASSERT(game_play_card(g, 0) == 1); /* seat 2 */
    TEST_ASSERT(game_play_card(g, 0) == 1); /* seat 3: Zap */
    TEST_ASSERT(game_play_card(g, 0) == 1); /* seat 0 */
    TEST_ASSERT(game_resolve_round(g) == GAME_BOT_WIN);
    TEST_ASSERT(game_current_seat(g) == 3);

    game_destroy(g);
    return 1;
}

static int test_game_4p_truco_and_partner_ai(void) {
    srand(12);
    Game g = game_create_with_mode("Jogador", GAME_MODE_4P);
    TEST_ASSERT(g != NULL);
    TEST_ASSERT(game_deal_cards(g) == 1);

    /* Bloqueio de Truco por dupla */
    TEST_ASSERT(game_can_request_truco(g, PLAYER_HUMAN) == 1);
    TEST_ASSERT(game_request_truco(g, PLAYER_HUMAN) == 1);
    TEST_ASSERT(game_truco_requester_seat(g) == 0);
    TEST_ASSERT(game_respond_truco(g, TRUCO_ACCEPT) == 1);
    TEST_ASSERT(game_stake(g) == 3);
    TEST_ASSERT(game_can_request_truco(g, PLAYER_HUMAN) == 0);
    TEST_ASSERT(game_can_request_truco(g, PLAYER_BOT) == 1);

    /* Parceiro bot (seat 2) descarta carta mais fraca quando humano (seat 0) ja esta vencendo com manilha */
    TEST_ASSERT(set_seat_hand(g, 0, RANK_4, SUIT_CLUBS,    RANK_5, SUIT_DIAMONDS, RANK_6, SUIT_DIAMONDS));
    TEST_ASSERT(set_seat_hand(g, 1, RANK_5, SUIT_HEARTS,   RANK_6, SUIT_HEARTS,   RANK_7, SUIT_SPADES));
    TEST_ASSERT(set_seat_hand(g, 2, RANK_7, SUIT_HEARTS,   RANK_4, SUIT_DIAMONDS, RANK_A, SUIT_SPADES));
    TEST_ASSERT(set_seat_hand(g, 3, RANK_3, SUIT_CLUBS,    RANK_2, SUIT_CLUBS,    RANK_K, SUIT_CLUBS));

    TEST_ASSERT(game_play_card(g, 0) == 1); /* seat 0 joga Zap (4 de Paus) */
    TEST_ASSERT(game_play_card(g, 0) == 1); /* seat 1 joga 5 de Copas */
    TEST_ASSERT(game_current_seat(g) == 2);

    Card partner_card;
    TEST_ASSERT(game_play_bot_card(g, &partner_card) == 1);
    TEST_ASSERT(partner_card.rank == RANK_4 && partner_card.suit == SUIT_DIAMONDS);

    /* Tambem descarta mais fraca quando e o ultimo a jogar e parceiro ja vence */
    TEST_ASSERT(game_play_card(g, 0) == 1); /* seat 3 joga 3 de Paus */
    TEST_ASSERT(game_resolve_round(g) == GAME_HUMAN_WIN);
    TEST_ASSERT(game_current_seat(g) == 0);

    /* Proxima mao (seat 1 abre) -> seat 2 joga por ultimo? Nao, seat 0 abre na vaza 2 */
    game_reset(g);
    TEST_ASSERT(game_deal_cards(g) == 1);
    TEST_ASSERT(game_request_truco(g, PLAYER_HUMAN) == 1);
    TEST_ASSERT(game_respond_truco(g, TRUCO_FOLD) == 1);
    TEST_ASSERT(game_deal_cards(g) == 1); /* seat 1 abre */
    TEST_ASSERT(game_current_seat(g) == 1);
    TEST_ASSERT(set_seat_hand(g, 1, RANK_5, SUIT_HEARTS,   RANK_6, SUIT_HEARTS,   RANK_7, SUIT_SPADES));
    TEST_ASSERT(set_seat_hand(g, 2, RANK_4, SUIT_DIAMONDS, RANK_5, SUIT_DIAMONDS, RANK_6, SUIT_DIAMONDS));
    TEST_ASSERT(set_seat_hand(g, 3, RANK_3, SUIT_CLUBS,    RANK_7, SUIT_HEARTS,   RANK_4, SUIT_HEARTS));
    TEST_ASSERT(set_seat_hand(g, 0, RANK_K, SUIT_CLUBS,    RANK_Q, SUIT_CLUBS,    RANK_J, SUIT_CLUBS));

    TEST_ASSERT(game_play_card(g, 0) == 1); /* seat 1: 5H */
    TEST_ASSERT(game_play_card(g, 0) == 1); /* seat 2: 4D */
    TEST_ASSERT(game_play_card(g, 0) == 1); /* seat 3: 3C */
    TEST_ASSERT(game_play_card(g, 0) == 1); /* seat 0: KC -> seat 3 venceu a vaza */
    TEST_ASSERT(game_resolve_round(g) == GAME_BOT_WIN);
    TEST_ASSERT(game_current_seat(g) == 3);

    TEST_ASSERT(game_play_card(g, 0) == 1); /* seat 3: 7H (manilha) */
    TEST_ASSERT(game_play_card(g, 0) == 1); /* seat 0: QC */
    TEST_ASSERT(game_current_seat(g) == 1);
    Card bot1_card;
    TEST_ASSERT(game_play_bot_card(g, &bot1_card) == 1);
    TEST_ASSERT(bot1_card.rank == RANK_6 && bot1_card.suit == SUIT_HEARTS);

    game_destroy(g);
    return 1;
}

static int test_game_4p_mao_de_11_and_ferro(void) {
    srand(13);
    Game g = game_create_with_mode("Jogador", GAME_MODE_4P);
    TEST_ASSERT(g != NULL);

    /* Dupla 1 com 11 pontos -> Mao de 11 */
    player_add_score(game_player_at(g, 0), 11);
    player_add_score(game_player_at(g, 2), 11);
    TEST_ASSERT(game_deal_cards(g) == 1);
    TEST_ASSERT(game_hand_mode(g) == HAND_MAO_DE_11);
    TEST_ASSERT(game_is_mao_de_11_pending(g) == 1);
    TEST_ASSERT(game_mao_de_11_player(g) == PLAYER_HUMAN);
    TEST_ASSERT(game_respond_mao_de_11(g, 0) == 1);
    TEST_ASSERT(game_team_score(g, 1) == 1);
    TEST_ASSERT(player_score(game_player_at(g, 3)) == 1);

    /* Ambas duplas com 11 -> Mao de Ferro */
    game_reset(g);
    player_add_score(game_player_at(g, 0), 11);
    player_add_score(game_player_at(g, 2), 11);
    player_add_score(game_player_at(g, 1), 11);
    player_add_score(game_player_at(g, 3), 11);
    TEST_ASSERT(game_deal_cards(g) == 1);
    TEST_ASSERT(game_hand_mode(g) == HAND_MAO_DE_FERRO);
    TEST_ASSERT(game_is_mao_de_11_pending(g) == 0);
    TEST_ASSERT(game_stake(g) == 1);
    TEST_ASSERT(game_can_request_truco(g, PLAYER_HUMAN) == 0);
    TEST_ASSERT(game_can_request_truco(g, PLAYER_BOT) == 0);

    /* Dupla 1 vence 2 vazas e fecha em 12 pontos */
    TEST_ASSERT(set_seat_hand(g, 0, RANK_4, SUIT_CLUBS,    RANK_7, SUIT_HEARTS,   RANK_4, SUIT_DIAMONDS));
    TEST_ASSERT(set_seat_hand(g, 1, RANK_4, SUIT_SPADES,   RANK_5, SUIT_DIAMONDS, RANK_6, SUIT_DIAMONDS));
    TEST_ASSERT(set_seat_hand(g, 2, RANK_5, SUIT_CLUBS,    RANK_6, SUIT_CLUBS,    RANK_7, SUIT_SPADES));
    TEST_ASSERT(set_seat_hand(g, 3, RANK_4, SUIT_HEARTS,   RANK_5, SUIT_HEARTS,   RANK_6, SUIT_HEARTS));

    for (int t = 0; t < 2; t++) {
        for (int s = 0; s < 4; s++) {
            TEST_ASSERT(game_play_card(g, 0) == 1);
        }
        TEST_ASSERT(game_resolve_round(g) == GAME_HUMAN_WIN);
    }
    TEST_ASSERT(game_resolve_hand(g) == GAME_HUMAN_WIN);
    TEST_ASSERT(game_is_over(g) == 1);
    TEST_ASSERT(game_match_winner(g) == GAME_HUMAN_WIN);
    TEST_ASSERT(game_team_score(g, 0) == GAME_WINNING_SCORE);
    TEST_ASSERT(player_score(game_player_at(g, 2)) == GAME_WINNING_SCORE);

    game_destroy(g);
    return 1;
}

static int test_game_vaza3_truco_after_bot_played(void) {
    srand(21);
    Game g = game_create("Jogador");
    TEST_ASSERT(g != NULL);

    /* 2P forte: Vaza 3 com Zap ja na mesa e mao do bot vazia -> deve aumentar */
    TEST_ASSERT(setup_fixed_hand(g,
                                 RANK_3, SUIT_CLUBS,    RANK_4, SUIT_HEARTS,   RANK_4, SUIT_DIAMONDS,
                                 RANK_4, SUIT_SPADES,   RANK_2, SUIT_CLUBS,    RANK_4, SUIT_CLUBS));
    TEST_ASSERT(play_trick_human_first(g, 0, 0, GAME_HUMAN_WIN));
    TEST_ASSERT(game_resolve_hand(g) == GAME_PENDING);
    TEST_ASSERT(play_trick_human_first(g, 0, 0, GAME_BOT_WIN));
    TEST_ASSERT(game_resolve_hand(g) == GAME_PENDING);
    TEST_ASSERT(game_current_turn(g) == PLAYER_BOT);
    TEST_ASSERT(game_play_card(g, 0) == 1); /* Bot abre Vaza 3 com Zap (fica com 0 cartas) */
    TEST_ASSERT(player_hand_size(game_player(g, PLAYER_BOT)) == 0);
    TEST_ASSERT(game_request_truco(g, PLAYER_HUMAN) == 1);
    TEST_ASSERT(game_bot_respond_truco(g) == TRUCO_RAISE);

    /* 2P fraca: Vaza 3 com 4 de Ouros na mesa e mao vazia -> deve correr (0x0) */
    game_reset(g);
    TEST_ASSERT(setup_fixed_hand(g,
                                 RANK_3, SUIT_CLUBS,    RANK_4, SUIT_HEARTS,   RANK_7, SUIT_HEARTS,
                                 RANK_4, SUIT_SPADES,   RANK_2, SUIT_CLUBS,    RANK_4, SUIT_DIAMONDS));
    TEST_ASSERT(play_trick_human_first(g, 0, 0, GAME_HUMAN_WIN));
    TEST_ASSERT(game_resolve_hand(g) == GAME_PENDING);
    TEST_ASSERT(play_trick_human_first(g, 0, 0, GAME_BOT_WIN));
    TEST_ASSERT(game_resolve_hand(g) == GAME_PENDING);
    TEST_ASSERT(game_play_card(g, 0) == 1); /* Bot abre Vaza 3 com 4 de Ouros */
    TEST_ASSERT(player_hand_size(game_player(g, PLAYER_BOT)) == 0);
    TEST_ASSERT(game_request_truco(g, PLAYER_HUMAN) == 1);
    TEST_ASSERT(game_bot_respond_truco(g) == TRUCO_FOLD);
    game_destroy(g);

    /* 4P Vaza 3: todos os bots ja jogaram (mao vazia), Dupla 2 tem Zap na mesa */
    Game g4 = game_create_with_mode("Jogador", GAME_MODE_4P);
    TEST_ASSERT(g4 != NULL);
    TEST_ASSERT(game_deal_cards(g4) == 1);
    TEST_ASSERT(set_seat_hand(g4, 0, RANK_3, SUIT_CLUBS,    RANK_4, SUIT_HEARTS,   RANK_4, SUIT_DIAMONDS));
    TEST_ASSERT(set_seat_hand(g4, 1, RANK_4, SUIT_SPADES,   RANK_2, SUIT_CLUBS,    RANK_4, SUIT_CLUBS));
    TEST_ASSERT(set_seat_hand(g4, 2, RANK_5, SUIT_DIAMONDS, RANK_5, SUIT_HEARTS,   RANK_7, SUIT_HEARTS));
    TEST_ASSERT(set_seat_hand(g4, 3, RANK_6, SUIT_DIAMONDS, RANK_6, SUIT_HEARTS,   RANK_5, SUIT_SPADES));

    /* Vaza 1: Dupla 1 vence (seat 0: 3C) */
    for (int s = 0; s < 4; s++) {
        TEST_ASSERT(game_play_card(g4, 0) == 1);
    }
    TEST_ASSERT(game_resolve_round(g4) == GAME_HUMAN_WIN);
    TEST_ASSERT(game_resolve_hand(g4) == GAME_PENDING);

    /* Vaza 2: Dupla 2 vence (seat 1: 2C), seat 1 abre a Vaza 3 */
    for (int s = 0; s < 4; s++) {
        TEST_ASSERT(game_play_card(g4, 0) == 1);
    }
    TEST_ASSERT(game_resolve_round(g4) == GAME_BOT_WIN);
    TEST_ASSERT(game_resolve_hand(g4) == GAME_PENDING);
    TEST_ASSERT(game_current_seat(g4) == 1);

    /* Vaza 3: seat 1 (Zap), seat 2 (7H), seat 3 (5S) jogam; humano (seat 0) truca por ultimo */
    TEST_ASSERT(game_play_card(g4, 0) == 1);
    TEST_ASSERT(game_play_card(g4, 0) == 1);
    TEST_ASSERT(game_play_card(g4, 0) == 1);
    TEST_ASSERT(game_current_seat(g4) == 0);
    TEST_ASSERT(player_hand_size(game_player_at(g4, 1)) == 0);
    TEST_ASSERT(player_hand_size(game_player_at(g4, 3)) == 0);
    TEST_ASSERT(game_request_truco(g4, PLAYER_HUMAN) == 1);
    TEST_ASSERT(game_bot_respond_truco(g4) == TRUCO_RAISE);

    game_destroy(g4);
    return 1;
}

static int test_game_4p_ai_edge_cases(void) {
    srand(22);

    /* Nao deve reportar vitoria garantida se ainda ha adversario por jogar */
    BotAI ai = bot_ai_create();
    TEST_ASSERT(ai != NULL);
    bot_ai_start_new_hand(ai);
    BotAIState st = {
        .trick_index = 1,
        .cards_on_table = 1,
        .human_started_trick = 1,
        .table_card_value = 1,
        .bot_table_card_value = 0,
        .human_tricks = 0,
        .bot_tricks = 1,
        .draw_tricks = 0,
        .first_trick_winner = 2,
        .human_score = 0,
        .bot_score = 0,
        .current_stake = 1,
        .truco_level = 0,
        .last_truco_caller = 0,
        .bot_already_played = 0,
        .has_pending_opponents = 1,
        .has_pending_ally = 0
    };
    int bot_vals[2] = {2, 3};
    TEST_ASSERT(bot_ai_evaluate_hand(ai, bot_vals, 2, &st) < 0.90f);
    bot_ai_destroy(ai);

    /* Parceiro descarta carta mais fraca quando aliado ja lidera com um 3 */
    Game g = game_create_with_mode("Jogador", GAME_MODE_4P);
    TEST_ASSERT(g != NULL);
    TEST_ASSERT(game_deal_cards(g) == 1);
    TEST_ASSERT(set_seat_hand(g, 0, RANK_3, SUIT_CLUBS,    RANK_5, SUIT_DIAMONDS, RANK_6, SUIT_DIAMONDS));
    TEST_ASSERT(set_seat_hand(g, 1, RANK_4, SUIT_DIAMONDS, RANK_5, SUIT_HEARTS,   RANK_6, SUIT_HEARTS));
    TEST_ASSERT(set_seat_hand(g, 2, RANK_7, SUIT_HEARTS,   RANK_4, SUIT_HEARTS,   RANK_A, SUIT_SPADES));
    TEST_ASSERT(set_seat_hand(g, 3, RANK_3, SUIT_DIAMONDS, RANK_2, SUIT_CLUBS,    RANK_K, SUIT_CLUBS));

    TEST_ASSERT(game_play_card(g, 0) == 1); /* seat 0: 3C */
    TEST_ASSERT(game_play_card(g, 0) == 1); /* seat 1: 4D */
    TEST_ASSERT(game_current_seat(g) == 2);
    Card partner_card;
    TEST_ASSERT(game_play_bot_card(g, &partner_card) == 1);
    TEST_ASSERT(partner_card.rank == RANK_4 && partner_card.suit == SUIT_HEARTS);

    /* Atribuicao exata do seat quando Bot 2 (seat 3) aumenta o Truco */
    game_reset(g);
    TEST_ASSERT(game_deal_cards(g) == 1);
    TEST_ASSERT(set_seat_hand(g, 0, RANK_5, SUIT_DIAMONDS, RANK_6, SUIT_DIAMONDS, RANK_7, SUIT_SPADES));
    TEST_ASSERT(set_seat_hand(g, 1, RANK_4, SUIT_DIAMONDS, RANK_5, SUIT_DIAMONDS, RANK_6, SUIT_HEARTS));
    TEST_ASSERT(set_seat_hand(g, 2, RANK_4, SUIT_HEARTS,   RANK_5, SUIT_HEARTS,   RANK_6, SUIT_CLUBS));
    TEST_ASSERT(set_seat_hand(g, 3, RANK_4, SUIT_CLUBS,    RANK_7, SUIT_HEARTS,   RANK_3, SUIT_CLUBS));

    TEST_ASSERT(game_request_truco(g, PLAYER_HUMAN) == 1);
    TEST_ASSERT(game_bot_respond_truco(g) == TRUCO_RAISE);
    TEST_ASSERT(game_respond_truco(g, TRUCO_RAISE) == 1);
    TEST_ASSERT(game_truco_requester_seat(g) == 3);

    game_destroy(g);
    return 1;
}

int main(void) {
    printf("Executando testes unitarios do motor Game...\n");
    RUN_TEST(test_game_lifecycle_and_reset);
    RUN_TEST(test_game_alternating_starter);
    RUN_TEST(test_game_hand_tie_rules);
    RUN_TEST(test_game_truco_escalation);
    RUN_TEST(test_game_mao_de_11_and_ferro);
    RUN_TEST(test_game_history_and_bot_play);
    RUN_TEST(test_bot_ai_integration);
    RUN_TEST(test_game_4p_lifecycle_and_rotation);
    RUN_TEST(test_game_4p_tricks_and_ties);
    RUN_TEST(test_game_4p_truco_and_partner_ai);
    RUN_TEST(test_game_4p_mao_de_11_and_ferro);
    RUN_TEST(test_game_vaza3_truco_after_bot_played);
    RUN_TEST(test_game_4p_ai_edge_cases);

    printf("Resumo test_game: %d/%d passaram.\n",
           g_tests_run - g_tests_failed, g_tests_run);
    return g_tests_failed == 0 ? 0 : 1;
}
