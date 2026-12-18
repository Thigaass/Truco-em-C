#include <stdlib.h>
#include "game.h"
#include "bot_ai.h"
#include "deck.h"
#include "player.h"
#include "list.h"
#include "stack.h"

struct game {
    Deck baralho;
    Player jogador_humano;
    Player computador;
    BotAI ia_bot;
    List cartas_na_mesa;
    Stack historico_de_jogadas;
    PlayerType quem_joga;
    PlayerType proximo_a_abrir_mao;
    PlayerType primeiro_na_mesa;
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
    unsigned valor_truco_pendente;
    int possui_ultimo_truco;
    PlayerType ultimo_que_trucou;
    GameHandMode modo_mao;
    int mao_de_11_pendente;
    PlayerType jogador_mao_de_11;
};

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

static void fill_bot_ai_state(Game g, BotAIState *st,
                              int bot_values[GAME_HAND_SIZE],
                              unsigned *bot_count_out) {
    unsigned count = player_hand_size(g->computador);
    if (count > GAME_HAND_SIZE) {
        count = GAME_HAND_SIZE;
    }
    for (unsigned i = 0; i < count; i++) {
        bot_values[i] = bot_ai_card_value(player_get_card(g->computador, i));
    }
    *bot_count_out = count;

    unsigned table_size = list_size(g->cartas_na_mesa);
    int table_val = 0;
    int bot_table_val = 0;
    int human_started = (g->quem_joga == PLAYER_HUMAN) ? 1 : 0;

    if (table_size == 1) {
        void *elem = NULL;
        if (list_front(g->cartas_na_mesa, &elem) && elem != NULL) {
            int val = bot_ai_card_value((const Card *)elem);
            human_started = (g->primeiro_na_mesa == PLAYER_HUMAN) ? 1 : 0;
            if (human_started) {
                table_val = val;
            } else {
                bot_table_val = val;
            }
        }
    }

    st->trick_index = (g->vaza_atual > 0) ? (g->vaza_atual - 1) : 0;
    st->cards_on_table = table_size;
    st->human_started_trick = human_started;
    st->table_card_value = table_val;
    st->bot_table_card_value = bot_table_val;
    st->human_tricks = g->vazas_vencidas_humano;
    st->bot_tricks = g->vazas_vencidas_computador;
    st->draw_tricks = g->vazas_empatadas;

    if (g->vencedor_primeira_vaza == GAME_HUMAN_WIN) {
        st->first_trick_winner = 1;
    } else if (g->vencedor_primeira_vaza == GAME_BOT_WIN) {
        st->first_trick_winner = 2;
    } else {
        st->first_trick_winner = 0;
    }

    st->human_score = player_score(g->jogador_humano);
    st->bot_score = player_score(g->computador);
    st->current_stake = g->valor_mao;
    st->truco_level = stake_to_truco_level(g->valor_mao);

    if (!g->possui_ultimo_truco) {
        st->last_truco_caller = 0;
    } else if (g->ultimo_que_trucou == PLAYER_HUMAN) {
        st->last_truco_caller = 1;
    } else {
        st->last_truco_caller = 2;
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
    Player target = NULL;
    if (winner == GAME_HUMAN_WIN) {
        target = g->jogador_humano;
    } else if (winner == GAME_BOT_WIN) {
        target = g->computador;
    }
    if (target == NULL) {
        return;
    }

    unsigned current = player_score(target);
    if (current >= GAME_WINNING_SCORE) {
        return;
    }
    unsigned remaining = GAME_WINNING_SCORE - current;
    unsigned capped = (points > remaining) ? remaining : points;
    player_add_score(target, capped);
}

Game game_create(const char *human_name) {
    Game g = malloc(sizeof(*g));
    if (g == NULL) {
        return NULL;
    }

    g->baralho = deck_create();
    g->jogador_humano = player_create(human_name, PLAYER_HUMAN);
    g->computador = player_create("Bot", PLAYER_BOT);
    g->ia_bot = bot_ai_create();
    g->cartas_na_mesa = list_create();
    g->historico_de_jogadas = stack_create();

    if (g->baralho == NULL || g->jogador_humano == NULL || g->computador == NULL ||
        g->ia_bot == NULL || g->cartas_na_mesa == NULL || g->historico_de_jogadas == NULL) {
        deck_destroy(g->baralho);
        player_destroy(g->jogador_humano);
        player_destroy(g->computador);
        bot_ai_destroy(g->ia_bot);
        list_destroy(g->cartas_na_mesa);
        stack_destroy(g->historico_de_jogadas);
        free(g);
        return NULL;
    }

    g->quem_joga = PLAYER_HUMAN;
    g->proximo_a_abrir_mao = PLAYER_HUMAN;
    g->primeiro_na_mesa = PLAYER_HUMAN;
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
    g->valor_truco_pendente = 0;
    g->possui_ultimo_truco = 0;
    g->ultimo_que_trucou = PLAYER_HUMAN;
    g->modo_mao = HAND_NORMAL;
    g->mao_de_11_pendente = 0;
    g->jogador_mao_de_11 = PLAYER_HUMAN;

    return g;
}

void game_destroy(Game g) {
    if (g == NULL) {
        return;
    }

    clear_table(g);
    clear_history(g);
    deck_destroy(g->baralho);
    player_destroy(g->jogador_humano);
    player_destroy(g->computador);
    bot_ai_destroy(g->ia_bot);
    list_destroy(g->cartas_na_mesa);
    stack_destroy(g->historico_de_jogadas);
    free(g);
}

void game_reset(Game g) {
    if (g == NULL) {
        return;
    }

    clear_table(g);
    clear_history(g);
    player_clear_hand(g->jogador_humano);
    player_clear_hand(g->computador);
    player_reset_score(g->jogador_humano);
    player_reset_score(g->computador);
    deck_reset(g->baralho);
    bot_ai_reset_match(g->ia_bot);

    g->quem_joga = PLAYER_HUMAN;
    g->proximo_a_abrir_mao = PLAYER_HUMAN;
    g->primeiro_na_mesa = PLAYER_HUMAN;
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
    g->valor_truco_pendente = 0;
    g->possui_ultimo_truco = 0;
    g->ultimo_que_trucou = PLAYER_HUMAN;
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

    player_clear_hand(g->jogador_humano);
    player_clear_hand(g->computador);

    for (int i = 0; i < GAME_HAND_SIZE; i++) {
        Player targets[2] = {g->jogador_humano, g->computador};
        for (int t = 0; t < 2; t++) {
            Card *card = deck_draw(g->baralho);
            if (card == NULL || !player_receive_card(targets[t], card)) {
                card_destroy(card);
                player_clear_hand(g->jogador_humano);
                player_clear_hand(g->computador);
                return 0;
            }
        }
    }

    g->quem_joga = g->proximo_a_abrir_mao;
    g->proximo_a_abrir_mao = other_player(g->proximo_a_abrir_mao);
    g->primeiro_na_mesa = g->quem_joga;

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
    bot_ai_start_new_hand(g->ia_bot);

    unsigned h_score = player_score(g->jogador_humano);
    unsigned b_score = player_score(g->computador);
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
    if (list_size(g->cartas_na_mesa) >= 2) {
        return 0;
    }

    PlayerType current_type = g->quem_joga;
    Player jogador_atual = (current_type == PLAYER_HUMAN) ? g->jogador_humano : g->computador;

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

    if (before_size == 0) {
        g->primeiro_na_mesa = current_type;
    }

    GameHistoryEntry *entry = malloc(sizeof *entry);
    if (entry != NULL) {
        entry->player = current_type;
        entry->card = *carta;
        entry->trick = g->vaza_atual;
        if (!stack_push(g->historico_de_jogadas, entry)) {
            free(entry);
        }
    }

    int card_val = bot_ai_card_value(carta);
    if (current_type == PLAYER_HUMAN) {
        bot_ai_register_player_card(g->ia_bot, card_val);
    } else {
        bot_ai_register_bot_card(g->ia_bot, card_val);
    }

    g->quem_joga = other_player(current_type);
    return 1;
}

int game_play_bot_card(Game g, Card *played_out) {
    if (g == NULL || g->mao_finalizada || game_is_over(g)) {
        return 0;
    }
    if (g->truco_pendente || g->mao_de_11_pendente) {
        return 0;
    }
    if (g->quem_joga != PLAYER_BOT || list_size(g->cartas_na_mesa) >= 2) {
        return 0;
    }

    unsigned bot_count = player_hand_size(g->computador);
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
        fill_bot_ai_state(g, &st, bot_values, &count);
        index = bot_ai_choose_card_index(g->ia_bot, bot_values, count, &st);
    }

    const Card *chosen = player_get_card(g->computador, index);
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
    if (g == NULL || list_size(g->cartas_na_mesa) != 2) {
        return GAME_ERROR;
    }

    void *carta1 = NULL;
    void *carta2 = NULL;
    if (!list_front(g->cartas_na_mesa, &carta1) ||
        !list_back(g->cartas_na_mesa, &carta2)) {
        return GAME_ERROR;
    }

    int resultado = card_compare((const Card *)carta1, (const Card *)carta2);
    GameResult vencedor = GAME_DRAW;

    if (resultado > 0) {
        vencedor = (g->primeiro_na_mesa == PLAYER_HUMAN) ? GAME_HUMAN_WIN : GAME_BOT_WIN;
    } else if (resultado < 0) {
        vencedor = (g->primeiro_na_mesa == PLAYER_HUMAN) ? GAME_BOT_WIN : GAME_HUMAN_WIN;
    }

    if (vencedor == GAME_HUMAN_WIN) {
        g->vazas_vencidas_humano++;
        g->quem_joga = PLAYER_HUMAN;
    } else if (vencedor == GAME_BOT_WIN) {
        g->vazas_vencidas_computador++;
        g->quem_joga = PLAYER_BOT;
    } else {
        g->vazas_empatadas++;
        g->quem_joga = g->primeiro_na_mesa;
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
        bot_ai_register_hand_end(g->ia_bot, vencedor == GAME_HUMAN_WIN, 0);
    }

    return vencedor;
}

int game_is_over(Game g) {
    if (g == NULL) {
        return 0;
    }
    return player_score(g->jogador_humano) >= GAME_WINNING_SCORE ||
           player_score(g->computador) >= GAME_WINNING_SCORE;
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

    g->truco_pendente = 1;
    g->autor_truco_pendente = requester;
    g->valor_truco_pendente = next;
    if (requester == PLAYER_HUMAN) {
        bot_ai_register_player_truco(g->ia_bot);
    }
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
        bot_ai_register_hand_end(g->ia_bot, winner == GAME_HUMAN_WIN, 1);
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
        g->valor_truco_pendente = next;
        if (g->autor_truco_pendente == PLAYER_HUMAN) {
            bot_ai_register_player_truco(g->ia_bot);
        }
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
    bot_ai_register_hand_end(g->ia_bot, winner == GAME_HUMAN_WIN, 1);
    return 1;
}

Player game_player(Game g, PlayerType type) {
    if (g == NULL) {
        return NULL;
    }
    if (type == PLAYER_HUMAN) {
        return g->jogador_humano;
    }
    if (type == PLAYER_BOT) {
        return g->computador;
    }
    return NULL;
}

PlayerType game_current_turn(Game g) {
    if (g == NULL) {
        return PLAYER_HUMAN;
    }
    return g->quem_joga;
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
    if (player_score(g->jogador_humano) >= GAME_WINNING_SCORE) {
        return GAME_HUMAN_WIN;
    }
    if (player_score(g->computador) >= GAME_WINNING_SCORE) {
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

const Card *game_table_card(Game g, unsigned index, PlayerType *owner_out) {
    if (g == NULL) {
        return NULL;
    }

    unsigned size = list_size(g->cartas_na_mesa);
    if (index >= size) {
        return NULL;
    }

    void *elem = NULL;
    int ok = 0;
    if (index == 0) {
        ok = list_front(g->cartas_na_mesa, &elem);
        if (ok && owner_out != NULL) {
            *owner_out = g->primeiro_na_mesa;
        }
    } else if (index == 1) {
        ok = list_back(g->cartas_na_mesa, &elem);
        if (ok && owner_out != NULL) {
            *owner_out = other_player(g->primeiro_na_mesa);
        }
    }

    return ok ? (const Card *)elem : NULL;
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
    if (!game_can_request_truco(g, PLAYER_BOT)) {
        return 0;
    }

    BotAIState st;
    int bot_values[GAME_HAND_SIZE];
    unsigned count = 0;
    fill_bot_ai_state(g, &st, bot_values, &count);
    if (count == 0) {
        return 0;
    }

    return bot_ai_decide_request_truco(g->ia_bot, bot_values, count, &st);
}

TrucoDecision game_bot_respond_truco(Game g) {
    if (g == NULL || !g->truco_pendente || g->autor_truco_pendente != PLAYER_HUMAN) {
        return TRUCO_FOLD;
    }

    BotAIState st;
    int bot_values[GAME_HAND_SIZE];
    unsigned count = 0;
    fill_bot_ai_state(g, &st, bot_values, &count);
    if (count == 0) {
        return TRUCO_FOLD;
    }

    int next_level = (int)stake_to_truco_level(g->valor_truco_pendente);
    TrucoDecision dec = bot_ai_decide_truco_response(
        g->ia_bot, bot_values, count, &st, next_level);
    if (dec == TRUCO_RAISE && g->valor_truco_pendente >= GAME_WINNING_SCORE) {
        return TRUCO_ACCEPT;
    }
    return dec;
}

int game_bot_accepts_mao_de_11(Game g) {
    if (g == NULL || !g->mao_de_11_pendente || g->jogador_mao_de_11 != PLAYER_BOT) {
        return 0;
    }

    BotAIState st;
    int bot_values[GAME_HAND_SIZE];
    unsigned count = 0;
    fill_bot_ai_state(g, &st, bot_values, &count);
    if (count == 0) {
        return 0;
    }

    return bot_ai_decide_mao_de_11(g->ia_bot, bot_values, count, &st);
}
