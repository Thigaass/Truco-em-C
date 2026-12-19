#include <stdlib.h>
#include "game.h"
#include "bot_ai.h"
#include "deck.h"
#include "player.h"
#include "list.h"
#include "stack.h"

struct game {
    Deck baralho;
    GameMode modo_mesa;
    unsigned num_jogadores;
    Player jogadores[GAME_MAX_PLAYERS];
    BotAI ias_bots[GAME_MAX_PLAYERS];
    List cartas_na_mesa;
    unsigned mesa_donos[GAME_MAX_PLAYERS];
    Stack historico_de_jogadas;
    unsigned seat_atual;
    unsigned proximo_a_abrir_seat;
    unsigned primeiro_na_mesa_seat;
    unsigned vaza_atual;
    unsigned vazas_vencidas_humano;
    unsigned vazas_vencidas_computador;
    unsigned vazas_empatadas;
    GameResult vencedor_primeira_vaza;
    GameResult vencedor_mao;
    int mao_finalizada;
    unsigned valor_mao;
    int truco_pendente;
    PlayerType autor_truco_pendente;
    unsigned autor_truco_seat;
    unsigned valor_truco_pendente;
    int possui_ultimo_truco;
    PlayerType ultimo_que_trucou;
    unsigned ultimo_bot_respondedor_seat;
    GameHandMode modo_mao;
    int mao_de_11_pendente;
    PlayerType jogador_mao_de_11;
};

static unsigned seat_team(unsigned seat) {
    return seat % 2u;
}

static PlayerType team_to_player_type(unsigned team) {
    return (team == 0u) ? PLAYER_HUMAN : PLAYER_BOT;
}

static PlayerType other_player(PlayerType player) {
    return (player == PLAYER_HUMAN) ? PLAYER_BOT : PLAYER_HUMAN;
}

static unsigned stake_to_truco_level(unsigned stake) {
    switch (stake) {
        case 3:  return 1;
        case 6:  return 2;
        case 9:  return 3;
        case 12: return 4;
        default: return 0;
    }
}

static void clear_all_hands(Game g) {
    for (unsigned s = 0; s < g->num_jogadores; s++) {
        player_clear_hand(g->jogadores[s]);
    }
}

static void notify_all_bots_hand_end(Game g, GameResult winner, int was_fold) {
    for (unsigned b = 1; b < g->num_jogadores; b++) {
        if (g->ias_bots[b] == NULL) {
            continue;
        }
        unsigned b_team = seat_team(b);
        int opp_won = (b_team == 1u) ? (winner == GAME_HUMAN_WIN)
                                     : (winner == GAME_BOT_WIN);
        bot_ai_register_hand_end(g->ias_bots[b], opp_won, was_fold);
    }
}

static void notify_opposing_bots_truco(Game g, PlayerType requester_team_type) {
    unsigned req_team = (requester_team_type == PLAYER_HUMAN) ? 0u : 1u;
    for (unsigned b = 1; b < g->num_jogadores; b++) {
        if (g->ias_bots[b] != NULL && seat_team(b) != req_team) {
            bot_ai_register_player_truco(g->ias_bots[b]);
        }
    }
}

static void inspect_table_for_bot(Game g, unsigned bot_seat,
                                  int *max_ally_val_out, int *max_opp_val_out) {
    int max_ally = 0;
    int max_opp = 0;
    unsigned bot_team = seat_team(bot_seat);

    ListIter it = list_iter_begin(g->cartas_na_mesa);
    if (it != NULL) {
        unsigned idx = 0;
        void *elem = NULL;
        while (list_iter_is_valid(it) && list_iter_get(it, &elem)) {
            if (elem != NULL && idx < g->num_jogadores) {
                int val = bot_ai_card_value((const Card *)elem);
                unsigned owner_team = seat_team(g->mesa_donos[idx]);
                if (owner_team == bot_team) {
                    if (val > max_ally) {
                        max_ally = val;
                    }
                } else {
                    if (val > max_opp) {
                        max_opp = val;
                    }
                }
            }
            idx++;
            list_iter_next(it);
        }
        list_iter_destroy(it);
    }

    if (max_ally_val_out != NULL) {
        *max_ally_val_out = max_ally;
    }
    if (max_opp_val_out != NULL) {
        *max_opp_val_out = max_opp;
    }
}

static void fill_bot_ai_state(Game g, unsigned bot_seat, BotAIState *st,
                              int bot_values[GAME_HAND_SIZE],
                              unsigned *bot_count_out,
                              int *max_ally_val_out,
                              int *max_opp_val_out) {
    Player bot = g->jogadores[bot_seat];
    unsigned count = player_hand_size(bot);
    if (count > GAME_HAND_SIZE) {
        count = GAME_HAND_SIZE;
    }
    for (unsigned i = 0; i < count; i++) {
        bot_values[i] = bot_ai_card_value(player_get_card(bot, i));
    }
    *bot_count_out = count;

    unsigned bot_team = seat_team(bot_seat);
    unsigned table_size = list_size(g->cartas_na_mesa);
    int max_ally = 0;
    int max_opp = 0;
    inspect_table_for_bot(g, bot_seat, &max_ally, &max_opp);

    if (max_ally_val_out != NULL) {
        *max_ally_val_out = max_ally;
    }
    if (max_opp_val_out != NULL) {
        *max_opp_val_out = max_opp;
    }

    int opp_started = (seat_team(g->seat_atual) != bot_team) ? 1 : 0;
    unsigned ai_cards_on_table = 0;
    int table_val = 0;
    int bot_table_val = 0;

    if (table_size > 0) {
        if (max_opp > 0) {
            ai_cards_on_table = 1;
            opp_started = 1;
            table_val = max_opp;
            bot_table_val = max_ally;
        } else if (max_ally > 0) {
            ai_cards_on_table = 1;
            opp_started = 0;
            table_val = 0;
            bot_table_val = max_ally;
        }
    }

    st->trick_index = (g->vaza_atual > 0) ? (g->vaza_atual - 1) : 0;
    st->cards_on_table = ai_cards_on_table;
    st->human_started_trick = opp_started;
    st->table_card_value = table_val;
    st->bot_table_card_value = bot_table_val;

    int played_mask[GAME_MAX_PLAYERS] = {0};
    for (unsigned i = 0; i < table_size && i < g->num_jogadores; i++) {
        unsigned owner_seat = g->mesa_donos[i];
        if (owner_seat < g->num_jogadores) {
            played_mask[owner_seat] = 1;
        }
    }

    int has_pending_opponents = 0;
    int has_pending_ally = 0;
    for (unsigned s = 0; s < g->num_jogadores; s++) {
        if (s == bot_seat || played_mask[s]) {
            continue;
        }
        if (seat_team(s) == bot_team) {
            has_pending_ally = 1;
        } else {
            has_pending_opponents = 1;
        }
    }
    st->bot_already_played = (bot_seat < g->num_jogadores) ? played_mask[bot_seat] : 0;
    st->has_pending_opponents = has_pending_opponents;
    st->has_pending_ally = has_pending_ally;

    if (bot_team == 1u) {
        st->human_tricks = g->vazas_vencidas_humano;
        st->bot_tricks = g->vazas_vencidas_computador;
        st->human_score = player_score(g->jogadores[0]);
        st->bot_score = player_score(g->jogadores[1]);
    } else {
        st->human_tricks = g->vazas_vencidas_computador;
        st->bot_tricks = g->vazas_vencidas_humano;
        st->human_score = player_score(g->jogadores[1]);
        st->bot_score = player_score(g->jogadores[0]);
    }
    st->draw_tricks = g->vazas_empatadas;

    if (g->vencedor_primeira_vaza == GAME_HUMAN_WIN) {
        st->first_trick_winner = (bot_team == 1u) ? 1 : 2;
    } else if (g->vencedor_primeira_vaza == GAME_BOT_WIN) {
        st->first_trick_winner = (bot_team == 1u) ? 2 : 1;
    } else {
        st->first_trick_winner = 0;
    }

    st->current_stake = g->valor_mao;
    st->truco_level = stake_to_truco_level(g->valor_mao);

    if (!g->possui_ultimo_truco) {
        st->last_truco_caller = 0;
    } else {
        unsigned last_team = (g->ultimo_que_trucou == PLAYER_HUMAN) ? 0u : 1u;
        st->last_truco_caller = (last_team == bot_team) ? 2 : 1;
    }
}

static void clear_table(Game g) {
    void *element = NULL;
    while (list_remove_begin(g->cartas_na_mesa, &element)) {
        card_destroy((Card *)element);
    }
}

static void clear_history(Game g) {
    void *element = NULL;
    while (stack_pop(g->historico_de_jogadas, &element)) {
        free(element);
    }
}

static void award_hand_points(Game g, GameResult winner, unsigned points) {
    unsigned team_base = 0;
    if (winner == GAME_HUMAN_WIN) {
        team_base = 0u;
    } else if (winner == GAME_BOT_WIN) {
        team_base = 1u;
    } else {
        return;
    }

    Player primary = g->jogadores[team_base];
    unsigned current = player_score(primary);
    if (current >= GAME_WINNING_SCORE) {
        return;
    }
    unsigned remaining = GAME_WINNING_SCORE - current;
    unsigned capped = (points > remaining) ? remaining : points;

    player_add_score(primary, capped);
    if (g->num_jogadores == GAME_MODE_4P && team_base + 2u < g->num_jogadores) {
        player_add_score(g->jogadores[team_base + 2u], capped);
    }
}

Game game_create_with_mode(const char *human_name, GameMode mode) {
    if (mode != GAME_MODE_2P && mode != GAME_MODE_4P) {
        return NULL;
    }

    Game g = calloc(1, sizeof(*g));
    if (g == NULL) {
        return NULL;
    }

    g->modo_mesa = mode;
    g->num_jogadores = (unsigned)mode;
    g->baralho = deck_create();
    g->cartas_na_mesa = list_create();
    g->historico_de_jogadas = stack_create();

    g->jogadores[0] = player_create(human_name, PLAYER_HUMAN);
    if (mode == GAME_MODE_2P) {
        g->jogadores[1] = player_create("Bot", PLAYER_BOT);
    } else {
        g->jogadores[1] = player_create("Bot 1", PLAYER_BOT);
        g->jogadores[2] = player_create("Parceiro", PLAYER_BOT);
        g->jogadores[3] = player_create("Bot 2", PLAYER_BOT);
    }

    int alloc_ok = (g->baralho != NULL && g->cartas_na_mesa != NULL &&
                    g->historico_de_jogadas != NULL);
    for (unsigned s = 0; s < g->num_jogadores; s++) {
        if (g->jogadores[s] == NULL) {
            alloc_ok = 0;
        }
    }

    g->ias_bots[0] = NULL;
    for (unsigned b = 1; b < g->num_jogadores; b++) {
        g->ias_bots[b] = bot_ai_create();
        if (g->ias_bots[b] == NULL) {
            alloc_ok = 0;
        }
    }

    if (!alloc_ok) {
        game_destroy(g);
        return NULL;
    }

    g->seat_atual = 0;
    g->proximo_a_abrir_seat = 0;
    g->primeiro_na_mesa_seat = 0;
    g->vaza_atual = 1;
    g->vazas_vencidas_humano = 0;
    g->vazas_vencidas_computador = 0;
    g->vazas_empatadas = 0;
    g->vencedor_primeira_vaza = GAME_PENDING;
    g->vencedor_mao = GAME_PENDING;
    g->mao_finalizada = 1;
    g->valor_mao = 1;
    g->truco_pendente = 0;
    g->autor_truco_pendente = PLAYER_HUMAN;
    g->autor_truco_seat = 0;
    g->valor_truco_pendente = 0;
    g->possui_ultimo_truco = 0;
    g->ultimo_que_trucou = PLAYER_HUMAN;
    g->ultimo_bot_respondedor_seat = 1u;
    g->modo_mao = HAND_NORMAL;
    g->mao_de_11_pendente = 0;
    g->jogador_mao_de_11 = PLAYER_HUMAN;

    return g;
}

Game game_create(const char *human_name) {
    return game_create_with_mode(human_name, GAME_MODE_2P);
}

void game_destroy(Game g) {
    if (g == NULL) {
        return;
    }

    if (g->cartas_na_mesa != NULL) {
        clear_table(g);
        list_destroy(g->cartas_na_mesa);
    }
    if (g->historico_de_jogadas != NULL) {
        clear_history(g);
        stack_destroy(g->historico_de_jogadas);
    }
    deck_destroy(g->baralho);
    for (unsigned s = 0; s < GAME_MAX_PLAYERS; s++) {
        player_destroy(g->jogadores[s]);
        bot_ai_destroy(g->ias_bots[s]);
    }
    free(g);
}

void game_reset(Game g) {
    if (g == NULL) {
        return;
    }

    clear_table(g);
    clear_history(g);
    for (unsigned s = 0; s < g->num_jogadores; s++) {
        player_clear_hand(g->jogadores[s]);
        player_reset_score(g->jogadores[s]);
        if (g->ias_bots[s] != NULL) {
            bot_ai_reset_match(g->ias_bots[s]);
        }
    }
    deck_reset(g->baralho);

    g->seat_atual = 0;
    g->proximo_a_abrir_seat = 0;
    g->primeiro_na_mesa_seat = 0;
    g->vaza_atual = 1;
    g->vazas_vencidas_humano = 0;
    g->vazas_vencidas_computador = 0;
    g->vazas_empatadas = 0;
    g->vencedor_primeira_vaza = GAME_PENDING;
    g->vencedor_mao = GAME_PENDING;
    g->mao_finalizada = 1;
    g->valor_mao = 1;
    g->truco_pendente = 0;
    g->autor_truco_pendente = PLAYER_HUMAN;
    g->autor_truco_seat = 0;
    g->valor_truco_pendente = 0;
    g->possui_ultimo_truco = 0;
    g->ultimo_que_trucou = PLAYER_HUMAN;
    g->ultimo_bot_respondedor_seat = 1u;
    g->modo_mao = HAND_NORMAL;
    g->mao_de_11_pendente = 0;
    g->jogador_mao_de_11 = PLAYER_HUMAN;
}

int game_deal_cards(Game g) {
    if (g == NULL || game_is_over(g)) {
        return 0;
    }
    if (list_size(g->cartas_na_mesa) > 0 || !g->mao_finalizada) {
        return 0;
    }
    if (!deck_reset(g->baralho) || !deck_shuffle(g->baralho)) {
        return 0;
    }

    clear_all_hands(g);

    for (int i = 0; i < GAME_HAND_SIZE; i++) {
        for (unsigned s = 0; s < g->num_jogadores; s++) {
            Card *card = deck_draw(g->baralho);
            if (card == NULL || !player_receive_card(g->jogadores[s], card)) {
                card_destroy(card);
                clear_all_hands(g);
                return 0;
            }
        }
    }

    g->seat_atual = g->proximo_a_abrir_seat;
    g->proximo_a_abrir_seat = (g->proximo_a_abrir_seat + 1u) % g->num_jogadores;
    g->primeiro_na_mesa_seat = g->seat_atual;

    g->vaza_atual = 1;
    g->vazas_vencidas_humano = 0;
    g->vazas_vencidas_computador = 0;
    g->vazas_empatadas = 0;
    g->vencedor_primeira_vaza = GAME_PENDING;
    g->vencedor_mao = GAME_PENDING;
    g->mao_finalizada = 0;
    g->truco_pendente = 0;
    g->valor_truco_pendente = 0;
    g->possui_ultimo_truco = 0;
    g->ultimo_bot_respondedor_seat = 1u;

    for (unsigned b = 1; b < g->num_jogadores; b++) {
        bot_ai_start_new_hand(g->ias_bots[b]);
    }

    unsigned h_score = player_score(g->jogadores[0]);
    unsigned b_score = player_score(g->jogadores[1]);
    unsigned eleven = GAME_WINNING_SCORE - 1;

    if (h_score == eleven && b_score == eleven) {
        g->modo_mao = HAND_MAO_DE_FERRO;
        g->valor_mao = 1;
        g->mao_de_11_pendente = 0;
    } else if (h_score == eleven || b_score == eleven) {
        g->modo_mao = HAND_MAO_DE_11;
        g->valor_mao = 1;
        g->mao_de_11_pendente = 1;
        g->jogador_mao_de_11 = (h_score == eleven) ? PLAYER_HUMAN : PLAYER_BOT;
    } else {
        g->modo_mao = HAND_NORMAL;
        g->valor_mao = 1;
        g->mao_de_11_pendente = 0;
    }

    return 1;
}

int game_play_card(Game g, unsigned index) {
    if (g == NULL || g->mao_finalizada || game_is_over(g)) {
        return 0;
    }
    if (g->truco_pendente || g->mao_de_11_pendente) {
        return 0;
    }
    if (list_size(g->cartas_na_mesa) >= g->num_jogadores) {
        return 0;
    }

    unsigned current_seat = g->seat_atual;
    Player jogador_atual = g->jogadores[current_seat];

    Card *carta = player_play_card(jogador_atual, index);
    if (carta == NULL) {
        return 0;
    }

    unsigned before_size = list_size(g->cartas_na_mesa);
    if (!list_insert_end(g->cartas_na_mesa, carta)) {
        if (!player_receive_card(jogador_atual, carta)) {
            card_destroy(carta);
        }
        return 0;
    }

    g->mesa_donos[before_size] = current_seat;
    if (before_size == 0) {
        g->primeiro_na_mesa_seat = current_seat;
    }

    GameHistoryEntry *entry = malloc(sizeof *entry);
    if (entry != NULL) {
        entry->player = (current_seat == 0u) ? PLAYER_HUMAN : PLAYER_BOT;
        entry->seat = current_seat;
        entry->card = *carta;
        entry->trick = g->vaza_atual;
        if (!stack_push(g->historico_de_jogadas, entry)) {
            free(entry);
        }
    }

    int card_val = bot_ai_card_value(carta);
    unsigned played_team = seat_team(current_seat);
    for (unsigned b = 1; b < g->num_jogadores; b++) {
        if (g->ias_bots[b] == NULL) {
            continue;
        }
        if (seat_team(b) == played_team) {
            bot_ai_register_bot_card(g->ias_bots[b], card_val);
        } else {
            bot_ai_register_player_card(g->ias_bots[b], card_val);
        }
    }

    g->seat_atual = (current_seat + 1u) % g->num_jogadores;
    return 1;
}

int game_play_bot_card(Game g, Card *played_out) {
    if (g == NULL || g->mao_finalizada || game_is_over(g)) {
        return 0;
    }
    if (g->truco_pendente || g->mao_de_11_pendente) {
        return 0;
    }
    unsigned table_size = list_size(g->cartas_na_mesa);
    if (g->seat_atual == 0u || table_size >= g->num_jogadores) {
        return 0;
    }

    unsigned bot_seat = g->seat_atual;
    Player bot = g->jogadores[bot_seat];
    unsigned bot_count = player_hand_size(bot);
    if (bot_count == 0) {
        return 0;
    }

    unsigned index = 0;
    if (g->modo_mao == HAND_MAO_DE_FERRO) {
        index = (unsigned)rand() % bot_count;
    } else {
        BotAIState st;
        int bot_values[GAME_HAND_SIZE];
        unsigned count = 0;
        int max_ally = 0;
        int max_opp = 0;
        fill_bot_ai_state(g, bot_seat, &st, bot_values, &count, &max_ally, &max_opp);

        if (g->num_jogadores == GAME_MODE_4P &&
            max_ally > 0 && max_ally > max_opp &&
            (table_size == g->num_jogadores - 1u || max_ally >= 10)) {
            int min_val = bot_values[0];
            index = 0;
            for (unsigned i = 1; i < count; i++) {
                if (bot_values[i] < min_val) {
                    min_val = bot_values[i];
                    index = i;
                }
            }
        } else {
            if (g->num_jogadores == GAME_MODE_4P && max_ally > max_opp) {
                st.table_card_value = max_ally;
            }
            index = bot_ai_choose_card_index(g->ias_bots[bot_seat], bot_values, count, &st);
        }
    }

    const Card *chosen = player_get_card(bot, index);
    if (chosen == NULL) {
        return 0;
    }

    Card snapshot = *chosen;
    if (!game_play_card(g, index)) {
        return 0;
    }

    if (played_out != NULL) {
        *played_out = snapshot;
    }
    return 1;
}

GameResult game_resolve_round(Game g) {
    if (g == NULL || list_size(g->cartas_na_mesa) != g->num_jogadores) {
        return GAME_ERROR;
    }

    ListIter it = list_iter_begin(g->cartas_na_mesa);
    if (it == NULL) {
        return GAME_ERROR;
    }

    const Card *best_card = NULL;
    unsigned best_seat = g->primeiro_na_mesa_seat;
    int team0_has_best = 0;
    int team1_has_best = 0;

    unsigned idx = 0;
    void *elem = NULL;
    while (list_iter_is_valid(it) && list_iter_get(it, &elem)) {
        const Card *cur = (const Card *)elem;
        unsigned owner_seat = g->mesa_donos[idx];
        unsigned owner_team = seat_team(owner_seat);

        if (best_card == NULL) {
            best_card = cur;
            best_seat = owner_seat;
            team0_has_best = (owner_team == 0u);
            team1_has_best = (owner_team == 1u);
        } else {
            int cmp = card_compare(cur, best_card);
            if (cmp > 0) {
                best_card = cur;
                best_seat = owner_seat;
                team0_has_best = (owner_team == 0u);
                team1_has_best = (owner_team == 1u);
            } else if (cmp == 0) {
                if (owner_team == 0u) {
                    team0_has_best = 1;
                } else {
                    team1_has_best = 1;
                }
            }
        }
        idx++;
        list_iter_next(it);
    }
    list_iter_destroy(it);

    GameResult vencedor = GAME_DRAW;
    if (team0_has_best && team1_has_best) {
        vencedor = GAME_DRAW;
    } else if (team0_has_best) {
        vencedor = GAME_HUMAN_WIN;
    } else if (team1_has_best) {
        vencedor = GAME_BOT_WIN;
    }

    if (vencedor == GAME_HUMAN_WIN) {
        g->vazas_vencidas_humano++;
        g->seat_atual = best_seat;
    } else if (vencedor == GAME_BOT_WIN) {
        g->vazas_vencidas_computador++;
        g->seat_atual = best_seat;
    } else {
        g->vazas_empatadas++;
        g->seat_atual = g->primeiro_na_mesa_seat;
    }

    clear_table(g);

    if (g->vaza_atual == 1) {
        g->vencedor_primeira_vaza = vencedor;
    }
    g->vaza_atual++;

    return vencedor;
}

GameResult game_resolve_hand(Game g) {
    if (g == NULL) {
        return GAME_ERROR;
    }
    if (g->mao_finalizada) {
        return g->vencedor_mao;
    }

    GameResult vencedor = GAME_PENDING;

    if (g->vazas_vencidas_humano == 2) {
        vencedor = GAME_HUMAN_WIN;
    } else if (g->vazas_vencidas_computador == 2) {
        vencedor = GAME_BOT_WIN;
    } else if (g->vaza_atual == 3) {
        if (g->vazas_vencidas_humano == 1 && g->vazas_vencidas_computador == 0) {
            vencedor = GAME_HUMAN_WIN;
        } else if (g->vazas_vencidas_computador == 1 && g->vazas_vencidas_humano == 0) {
            vencedor = GAME_BOT_WIN;
        }
    } else if (g->vaza_atual == 4) {
        if (g->vazas_vencidas_humano > g->vazas_vencidas_computador) {
            vencedor = GAME_HUMAN_WIN;
        } else if (g->vazas_vencidas_computador > g->vazas_vencidas_humano) {
            vencedor = GAME_BOT_WIN;
        } else {
            vencedor = g->vencedor_primeira_vaza;
        }
    }

    if (vencedor != GAME_PENDING) {
        award_hand_points(g, vencedor, g->valor_mao);
        g->vencedor_mao = vencedor;
        g->mao_finalizada = 1;
        notify_all_bots_hand_end(g, vencedor, 0);
    }

    return vencedor;
}

int game_is_over(Game g) {
    if (g == NULL) {
        return 0;
    }
    return player_score(g->jogadores[0]) >= GAME_WINNING_SCORE ||
           player_score(g->jogadores[1]) >= GAME_WINNING_SCORE;
}

unsigned game_next_stake(unsigned current_stake) {
    switch (current_stake) {
        case 1: return 3;
        case 3: return 6;
        case 6: return 9;
        case 9: return 12;
        default: return 0;
    }
}

int game_can_request_truco(Game g, PlayerType requester) {
    if (g == NULL || g->mao_finalizada || game_is_over(g)) {
        return 0;
    }
    if (requester != PLAYER_HUMAN && requester != PLAYER_BOT) {
        return 0;
    }
    if (g->modo_mao != HAND_NORMAL || g->mao_de_11_pendente || g->truco_pendente) {
        return 0;
    }
    if (g->valor_mao >= GAME_WINNING_SCORE) {
        return 0;
    }
    if (g->possui_ultimo_truco && g->ultimo_que_trucou == requester) {
        return 0;
    }
    return game_next_stake(g->valor_mao) != 0;
}

int game_request_truco(Game g, PlayerType requester) {
    if (!game_can_request_truco(g, requester)) {
        return 0;
    }

    unsigned next = game_next_stake(g->valor_mao);
    if (next == 0) {
        return 0;
    }

    unsigned req_team = (requester == PLAYER_HUMAN) ? 0u : 1u;
    g->truco_pendente = 1;
    g->autor_truco_pendente = requester;
    g->autor_truco_seat = (seat_team(g->seat_atual) == req_team) ? g->seat_atual : req_team;
    g->valor_truco_pendente = next;
    notify_opposing_bots_truco(g, requester);
    return 1;
}

int game_respond_truco(Game g, TrucoDecision decision) {
    if (g == NULL || !g->truco_pendente) {
        return 0;
    }

    if (decision == TRUCO_FOLD) {
        GameResult winner = (g->autor_truco_pendente == PLAYER_HUMAN)
                                ? GAME_HUMAN_WIN
                                : GAME_BOT_WIN;
        award_hand_points(g, winner, g->valor_mao);
        clear_table(g);
        g->vencedor_mao = winner;
        g->mao_finalizada = 1;
        g->truco_pendente = 0;
        g->valor_truco_pendente = 0;
        notify_all_bots_hand_end(g, winner, 1);
        return 1;
    }

    if (decision == TRUCO_ACCEPT) {
        g->valor_mao = g->valor_truco_pendente;
        g->possui_ultimo_truco = 1;
        g->ultimo_que_trucou = g->autor_truco_pendente;
        g->truco_pendente = 0;
        g->valor_truco_pendente = 0;
        return 1;
    }

    if (decision == TRUCO_RAISE) {
        unsigned next = game_next_stake(g->valor_truco_pendente);
        if (next == 0) {
            return 0;
        }
        g->valor_mao = g->valor_truco_pendente;
        g->possui_ultimo_truco = 1;
        g->ultimo_que_trucou = g->autor_truco_pendente;
        g->autor_truco_pendente = other_player(g->autor_truco_pendente);
        if (g->autor_truco_pendente == PLAYER_HUMAN) {
            g->autor_truco_seat = 0u;
        } else if (g->ultimo_bot_respondedor_seat < g->num_jogadores &&
                   seat_team(g->ultimo_bot_respondedor_seat) == 1u) {
            g->autor_truco_seat = g->ultimo_bot_respondedor_seat;
        } else {
            g->autor_truco_seat = 1u;
        }
        g->valor_truco_pendente = next;
        notify_opposing_bots_truco(g, g->autor_truco_pendente);
        return 1;
    }

    return 0;
}

int game_has_pending_truco(Game g) {
    return g != NULL && g->truco_pendente;
}

PlayerType game_truco_requester(Game g) {
    if (g == NULL || !g->truco_pendente) {
        return PLAYER_HUMAN;
    }
    return g->autor_truco_pendente;
}

unsigned game_truco_requester_seat(Game g) {
    if (g == NULL || !g->truco_pendente) {
        return 0;
    }
    return g->autor_truco_seat;
}

unsigned game_pending_stake(Game g) {
    if (g == NULL || !g->truco_pendente) {
        return 0;
    }
    return g->valor_truco_pendente;
}

GameHandMode game_hand_mode(Game g) {
    if (g == NULL) {
        return HAND_NORMAL;
    }
    return g->modo_mao;
}

int game_is_mao_de_11_pending(Game g) {
    return g != NULL && g->mao_de_11_pendente;
}

PlayerType game_mao_de_11_player(Game g) {
    if (g == NULL || !g->mao_de_11_pendente) {
        return PLAYER_HUMAN;
    }
    return g->jogador_mao_de_11;
}

int game_respond_mao_de_11(Game g, int accept) {
    if (g == NULL || !g->mao_de_11_pendente) {
        return 0;
    }

    if (accept) {
        g->valor_mao = 3;
        g->mao_de_11_pendente = 0;
        return 1;
    }

    GameResult winner = (g->jogador_mao_de_11 == PLAYER_HUMAN)
                            ? GAME_BOT_WIN
                            : GAME_HUMAN_WIN;
    award_hand_points(g, winner, 1);
    clear_table(g);
    g->vencedor_mao = winner;
    g->mao_finalizada = 1;
    g->mao_de_11_pendente = 0;
    notify_all_bots_hand_end(g, winner, 1);
    return 1;
}

GameMode game_mode(Game g) {
    if (g == NULL) {
        return GAME_MODE_2P;
    }
    return g->modo_mesa;
}

unsigned game_num_players(Game g) {
    if (g == NULL) {
        return 0;
    }
    return g->num_jogadores;
}

Player game_player_at(Game g, unsigned seat) {
    if (g == NULL || seat >= g->num_jogadores) {
        return NULL;
    }
    return g->jogadores[seat];
}

Player game_player(Game g, PlayerType type) {
    if (g == NULL) {
        return NULL;
    }
    if (type == PLAYER_HUMAN) {
        return g->jogadores[0];
    }
    if (type == PLAYER_BOT) {
        return g->jogadores[1];
    }
    return NULL;
}

unsigned game_current_seat(Game g) {
    if (g == NULL) {
        return 0;
    }
    return g->seat_atual;
}

PlayerType game_current_turn(Game g) {
    if (g == NULL) {
        return PLAYER_HUMAN;
    }
    return (g->seat_atual == 0u) ? PLAYER_HUMAN : PLAYER_BOT;
}

unsigned game_player_team(Game g, unsigned seat) {
    if (g == NULL || seat >= g->num_jogadores) {
        return 0;
    }
    return seat_team(seat);
}

int game_is_seat_human(Game g, unsigned seat) {
    if (g == NULL || seat >= g->num_jogadores) {
        return 0;
    }
    return seat == 0u;
}

unsigned game_team_score(Game g, unsigned team) {
    if (g == NULL || team > 1u) {
        return 0;
    }
    return player_score(g->jogadores[team]);
}

unsigned game_current_trick(Game g) {
    if (g == NULL) {
        return 0;
    }
    return g->vaza_atual;
}

unsigned game_stake(Game g) {
    if (g == NULL) {
        return 0;
    }
    return g->valor_mao;
}

unsigned game_tricks_won(Game g, PlayerType type) {
    if (g == NULL) {
        return 0;
    }
    if (type == PLAYER_HUMAN) {
        return g->vazas_vencidas_humano;
    }
    if (type == PLAYER_BOT) {
        return g->vazas_vencidas_computador;
    }
    return 0;
}

int game_is_hand_over(Game g) {
    if (g == NULL) {
        return 0;
    }
    return g->mao_finalizada;
}

GameResult game_hand_winner(Game g) {
    if (g == NULL) {
        return GAME_ERROR;
    }
    return g->vencedor_mao;
}

GameResult game_match_winner(Game g) {
    if (g == NULL) {
        return GAME_ERROR;
    }
    if (player_score(g->jogadores[0]) >= GAME_WINNING_SCORE) {
        return GAME_HUMAN_WIN;
    }
    if (player_score(g->jogadores[1]) >= GAME_WINNING_SCORE) {
        return GAME_BOT_WIN;
    }
    return GAME_PENDING;
}

unsigned game_table_size(Game g) {
    if (g == NULL) {
        return 0;
    }
    return list_size(g->cartas_na_mesa);
}

const Card *game_table_card_at(Game g, unsigned index, unsigned *seat_out) {
    if (g == NULL) {
        return NULL;
    }

    unsigned size = list_size(g->cartas_na_mesa);
    if (index >= size) {
        return NULL;
    }

    ListIter it = list_iter_begin(g->cartas_na_mesa);
    if (it == NULL) {
        return NULL;
    }

    unsigned cur = 0;
    void *elem = NULL;
    int found = 0;
    while (list_iter_is_valid(it)) {
        if (cur == index) {
            found = list_iter_get(it, &elem);
            break;
        }
        cur++;
        list_iter_next(it);
    }
    list_iter_destroy(it);

    if (found && seat_out != NULL) {
        *seat_out = g->mesa_donos[index];
    }
    return found ? (const Card *)elem : NULL;
}

const Card *game_table_card(Game g, unsigned index, PlayerType *owner_out) {
    unsigned seat = 0;
    const Card *card = game_table_card_at(g, index, &seat);
    if (card != NULL && owner_out != NULL) {
        *owner_out = (seat == 0u) ? PLAYER_HUMAN : PLAYER_BOT;
    }
    return card;
}

unsigned game_history_size(Game g) {
    if (g == NULL) {
        return 0;
    }
    return stack_size(g->historico_de_jogadas);
}

unsigned game_get_recent_history(Game g, GameHistoryEntry *out, unsigned max_entries) {
    if (g == NULL || out == NULL || max_entries == 0) {
        return 0;
    }

    unsigned total = stack_size(g->historico_de_jogadas);
    if (total == 0) {
        return 0;
    }

    unsigned to_copy = (total < max_entries) ? total : max_entries;
    GameHistoryEntry **temp = malloc(to_copy * sizeof *temp);
    if (temp == NULL) {
        return 0;
    }

    unsigned popped = 0;
    void *elem = NULL;
    while (popped < to_copy && stack_pop(g->historico_de_jogadas, &elem)) {
        temp[popped] = (GameHistoryEntry *)elem;
        out[popped] = *temp[popped];
        popped++;
    }

    for (unsigned i = popped; i > 0; i--) {
        if (!stack_push(g->historico_de_jogadas, temp[i - 1])) {
            free(temp[i - 1]);
        }
    }

    free(temp);
    return popped;
}

int game_bot_wants_truco(Game g) {
    if (g == NULL) {
        return 0;
    }

    unsigned bot_seat = (g->seat_atual != 0u) ? g->seat_atual : 1u;
    PlayerType team_type = team_to_player_type(seat_team(bot_seat));
    if (!game_can_request_truco(g, team_type)) {
        return 0;
    }

    BotAIState st;
    int bot_values[GAME_HAND_SIZE];
    unsigned count = 0;
    fill_bot_ai_state(g, bot_seat, &st, bot_values, &count, NULL, NULL);
    if (count == 0) {
        return 0;
    }

    return bot_ai_decide_request_truco(g->ias_bots[bot_seat], bot_values, count, &st);
}

TrucoDecision game_bot_respond_truco(Game g) {
    if (g == NULL || !g->truco_pendente || g->autor_truco_pendente != PLAYER_HUMAN) {
        return TRUCO_FOLD;
    }

    int next_level = (int)stake_to_truco_level(g->valor_truco_pendente);
    int can_raise = (g->valor_truco_pendente < GAME_WINNING_SCORE);
    int any_accept = 0;

    for (unsigned b = 1; b < g->num_jogadores; b += 2) {
        BotAIState st;
        int bot_values[GAME_HAND_SIZE];
        unsigned count = 0;
        fill_bot_ai_state(g, b, &st, bot_values, &count, NULL, NULL);
        if (count == 0 && st.bot_table_card_value <= 0) {
            continue;
        }
        TrucoDecision dec = bot_ai_decide_truco_response(
            g->ias_bots[b], bot_values, count, &st, next_level);
        if (dec == TRUCO_RAISE && can_raise) {
            g->ultimo_bot_respondedor_seat = b;
            return TRUCO_RAISE;
        }
        if (dec == TRUCO_ACCEPT || dec == TRUCO_RAISE) {
            any_accept = 1;
        }
    }

    return any_accept ? TRUCO_ACCEPT : TRUCO_FOLD;
}

int game_bot_accepts_mao_de_11(Game g) {
    if (g == NULL || !g->mao_de_11_pendente || g->jogador_mao_de_11 != PLAYER_BOT) {
        return 0;
    }

    for (unsigned b = 1; b < g->num_jogadores; b += 2) {
        BotAIState st;
        int bot_values[GAME_HAND_SIZE];
        unsigned count = 0;
        fill_bot_ai_state(g, b, &st, bot_values, &count, NULL, NULL);
        if (count == 0) {
            continue;
        }
        if (bot_ai_decide_mao_de_11(g->ias_bots[b], bot_values, count, &st)) {
            return 1;
        }
    }

    return 0;
}
