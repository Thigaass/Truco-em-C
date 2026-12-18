#include <stdio.h>
#include <string.h>
#include "ui.h"

#define UI_INPUT_BUF_SIZE 64
#define UI_CARD_BUF_SIZE 32

static void format_card(const Card *card, char *buf, size_t buf_size, int hidden) {
    if (hidden) {
        snprintf(buf, buf_size, "?? (oculta)");
        return;
    }
    if (card == NULL || !card_to_string(card, buf, buf_size)) {
        snprintf(buf, buf_size, "?");
    }
}

static const char *truco_call_label(unsigned stake) {
    switch (stake) {
        case 3:  return "Truco (3 pontos)";
        case 6:  return "Seis (6 pontos)";
        case 9:  return "Nove (9 pontos)";
        case 12: return "Doze (12 pontos)";
        default: return "Aumento";
    }
}

static const char *mode_label(GameHandMode mode) {
    switch (mode) {
        case HAND_MAO_DE_11:    return "Mao de 11";
        case HAND_MAO_DE_FERRO: return "Mao de Ferro (cartas ocultas)";
        default:                return "Normal";
    }
}

int ui_read_int(int *value) {
    char line[UI_INPUT_BUF_SIZE];

    if (value == NULL) {
        return 0;
    }

    if (fgets(line, sizeof(line), stdin) == NULL) {
        return 0;
    }

    if (strchr(line, '\n') == NULL) {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {
        }
    }

    if (sscanf(line, "%d", value) != 1) {
        *value = -1;
    }

    return 1;
}

void ui_print_banner(void) {
    printf("========================================\n");
    printf("               TRUCO EM C               \n");
    printf("========================================\n");
}

int ui_prompt_menu(void) {
    int option = -1;

    for (;;) {
        printf("\nMenu Principal:\n");
        printf("  1 - Iniciar nova partida\n");
        printf("  2 - Ver regras e manilhas\n");
        printf("  0 - Sair\n");
        printf("Escolha uma opcao: ");

        if (!ui_read_int(&option)) {
            printf("\nEntrada encerrada. Saindo.\n");
            return 0;
        }

        if (option == 0 || option == 1 || option == 2) {
            return option;
        }

        printf("Opcao invalida. Digite 1, 2 ou 0.\n");
    }
}

void ui_print_rules(void) {
    printf("\n--- Regras do Truco Mineiro ---\n");
    printf("  - Baralho de 40 cartas: 4, 5, 6, 7, Q, J, K, A, 2, 3.\n");
    printf("  - Manilhas fixas (da mais forte para a mais fraca):\n");
    printf("      1. 4 de Paus (Zap)\n");
    printf("      2. 7 de Copas\n");
    printf("      3. As de Espadas (Espadilha)\n");
    printf("      4. 7 de Ouros\n");
    printf("  - Cada mao e disputada em melhor de 3 vazas.\n");
    printf("  - Partida vai ate %d pontos (apostas: 1 -> 3 -> 6 -> 9 -> 12).\n",
           GAME_WINNING_SCORE);
    printf("  - Mao de 11: com 11 pontos, o jogador decide se joga valendo 3.\n");
    printf("  - Mao de Ferro (11x11): cartas ocultas, valendo 1 ponto.\n");
}

void ui_print_scoreboard(Game g) {
    if (g == NULL) {
        return;
    }

    Player human = game_player(g, PLAYER_HUMAN);
    Player bot = game_player(g, PLAYER_BOT);

    printf("\n=== Placar (ate %d pontos) ===\n", GAME_WINNING_SCORE);
    printf("  %s: %u  |  %s: %u\n",
           player_name(human), player_score(human),
           player_name(bot), player_score(bot));
}

void ui_print_hand_state(Game g) {
    if (g == NULL) {
        return;
    }

    Player human = game_player(g, PLAYER_HUMAN);
    Player bot = game_player(g, PLAYER_BOT);
    int hidden = (game_hand_mode(g) == HAND_MAO_DE_FERRO);
    char buf[UI_CARD_BUF_SIZE];

    ui_print_scoreboard(g);
    printf("Mao: %s | Vaza: %u/3 | Valendo: %u pt(s) | Vazas: %s %u x %u %s\n",
           mode_label(game_hand_mode(g)),
           game_current_trick(g),
           game_stake(g),
           player_name(human), game_tricks_won(g, PLAYER_HUMAN),
           game_tricks_won(g, PLAYER_BOT), player_name(bot));

    unsigned table_count = game_table_size(g);
    printf("\nMesa (%u carta(s)):\n", table_count);
    if (table_count == 0) {
        printf("  (vazia)\n");
    } else {
        for (unsigned i = 0; i < table_count; i++) {
            PlayerType owner = PLAYER_HUMAN;
            const Card *c = game_table_card(g, i, &owner);
            const char *owner_name = (owner == PLAYER_HUMAN)
                                         ? player_name(human)
                                         : player_name(bot);
            format_card(c, buf, sizeof(buf), hidden);
            printf("  - %s jogou: %s%s\n",
                   owner_name,
                   buf,
                   (!hidden && card_is_manilha(c)) ? " (manilha)" : "");
        }
    }

    printf("\nCartas restantes de %s: %u\n",
           player_name(bot), player_hand_size(bot));

    unsigned hand_count = player_hand_size(human);
    printf("Sua mao (%u carta(s)):\n", hand_count);
    for (unsigned i = 0; i < hand_count; i++) {
        const Card *c = player_get_card(human, i);
        format_card(c, buf, sizeof(buf), hidden);
        printf("  [%u] %s%s\n",
               i + 1,
               buf,
               (!hidden && card_is_manilha(c)) ? " (manilha)" : "");
    }
}

int ui_prompt_mao_de_11(Game g) {
    if (g == NULL) {
        return -1;
    }

    Player human = game_player(g, PLAYER_HUMAN);
    char buf[UI_CARD_BUF_SIZE];

    ui_print_scoreboard(g);
    printf("\n=== MAO DE 11 ===\n");
    printf("Voce atingiu 11 pontos! Veja suas cartas e decida:\n");

    unsigned count = player_hand_size(human);
    for (unsigned i = 0; i < count; i++) {
        const Card *c = player_get_card(human, i);
        format_card(c, buf, sizeof(buf), 0);
        printf("  [%u] %s%s\n", i + 1, buf, card_is_manilha(c) ? " (manilha)" : "");
    }

    for (;;) {
        int option = -1;
        printf("\n  1 - Jogar (mao passa a valer 3 pontos)\n");
        printf("  0 - Correr (Bot ganha 1 ponto)\n");
        printf("Escolha: ");

        if (!ui_read_int(&option)) {
            printf("\nEntrada encerrada.\n");
            return -1;
        }
        if (option == 0 || option == 1) {
            return option;
        }
        printf("Opcao invalida. Digite 1 ou 0.\n");
    }
}

int ui_prompt_human_action(Game g, int can_truco, int *card_index_out) {
    if (g == NULL || card_index_out == NULL) {
        return 0;
    }

    unsigned hand_count = player_hand_size(game_player(g, PLAYER_HUMAN));
    unsigned next_stake = game_next_stake(game_stake(g));

    for (;;) {
        int option = -1;
        printf("\nSua vez:\n");
        if (hand_count > 0) {
            printf("  1..%u - Jogar carta correspondente\n", hand_count);
        }
        if (can_truco && next_stake > 0) {
            printf("  4    - Pedir %s\n", truco_call_label(next_stake));
        }
        printf("  5    - Ver historico recente de jogadas (%u)\n", game_history_size(g));
        printf("  0    - Abandonar partida\n");
        printf("Escolha: ");

        if (!ui_read_int(&option)) {
            printf("\nEntrada encerrada.\n");
            return 0;
        }

        if (option >= 1 && option <= (int)hand_count) {
            *card_index_out = option - 1;
            return 1;
        }
        if (option == 4 && can_truco && next_stake > 0) {
            return 2;
        }
        if (option == 5) {
            return 3;
        }
        if (option == 0) {
            return 0;
        }

        printf("Opcao invalida.\n");
    }
}

TrucoDecision ui_prompt_truco_response(Game g, unsigned proposed_stake, int can_raise) {
    if (g == NULL) {
        return TRUCO_FOLD;
    }

    Player bot = game_player(g, PLAYER_BOT);
    unsigned raise_stake = game_next_stake(proposed_stake);

    ui_print_hand_state(g);

    printf("\n>>> %s pediu %s! <<<\n",
           player_name(bot), truco_call_label(proposed_stake));

    for (;;) {
        int option = -1;
        printf("  1 - Aceitar (mao passa a valer %u pontos)\n", proposed_stake);
        printf("  2 - Correr (%s ganha %u ponto(s))\n",
               player_name(bot), game_stake(g));
        if (can_raise && raise_stake > 0) {
            printf("  3 - Aumentar para %s\n", truco_call_label(raise_stake));
        }
        printf("Escolha: ");

        if (!ui_read_int(&option)) {
            printf("\nEntrada encerrada. Correndo da mao.\n");
            return TRUCO_FOLD;
        }

        if (option == 1) {
            return TRUCO_ACCEPT;
        }
        if (option == 2) {
            return TRUCO_FOLD;
        }
        if (option == 3 && can_raise && raise_stake > 0) {
            return TRUCO_RAISE;
        }

        printf("Opcao invalida.\n");
    }
}

void ui_print_card_played(const char *player_name_str, const Card *card, int hidden) {
    char buf[UI_CARD_BUF_SIZE];
    format_card(card, buf, sizeof(buf), hidden);
    printf("\n%s jogou: %s%s\n",
           player_name_str != NULL ? player_name_str : "Jogador",
           buf,
           (!hidden && card_is_manilha(card)) ? " (manilha)" : "");
}

void ui_print_round_result(Game g, unsigned trick_num, GameResult result) {
    if (g == NULL) {
        return;
    }

    Player human = game_player(g, PLAYER_HUMAN);
    Player bot = game_player(g, PLAYER_BOT);

    printf("\n--- Resultado da Vaza %u ---\n", trick_num);
    if (result == GAME_HUMAN_WIN) {
        printf("  %s venceu a vaza!\n", player_name(human));
    } else if (result == GAME_BOT_WIN) {
        printf("  %s venceu a vaza!\n", player_name(bot));
    } else if (result == GAME_DRAW) {
        printf("  Vaza empatada (cangou)!\n");
    } else {
        printf("  Erro ao resolver a vaza.\n");
    }
}

void ui_print_hand_result(Game g, GameResult result, unsigned points_awarded, int by_fold) {
    if (g == NULL) {
        return;
    }

    Player human = game_player(g, PLAYER_HUMAN);
    Player bot = game_player(g, PLAYER_BOT);

    printf("\n=== Fim da Mao ===\n");
    if (result == GAME_HUMAN_WIN) {
        printf("  %s venceu a mao%s (+%u ponto(s))!\n",
               player_name(human),
               by_fold ? " por desistencia do oponente" : "",
               points_awarded);
    } else if (result == GAME_BOT_WIN) {
        printf("  %s venceu a mao%s (+%u ponto(s))!\n",
               player_name(bot),
               by_fold ? " por desistencia do oponente" : "",
               points_awarded);
    } else if (result == GAME_DRAW) {
        printf("  Mao empatada! Nenhum ponto atribuido.\n");
    }
    ui_print_scoreboard(g);
}

void ui_print_match_result(Game g) {
    if (g == NULL) {
        return;
    }

    Player human = game_player(g, PLAYER_HUMAN);
    Player bot = game_player(g, PLAYER_BOT);
    GameResult winner = game_match_winner(g);

    printf("\n========================================\n");
    printf("             FIM DE PARTIDA             \n");
    if (winner == GAME_HUMAN_WIN) {
        printf("  PARABENS! %s venceu a partida!\n", player_name(human));
    } else if (winner == GAME_BOT_WIN) {
        printf("  %s venceu a partida!\n", player_name(bot));
    }
    printf("  Placar final: %s %u x %u %s\n",
           player_name(human), player_score(human),
           player_score(bot), player_name(bot));
    printf("========================================\n");
}

void ui_print_history(Game g, unsigned max_entries) {
    if (g == NULL || max_entries == 0) {
        return;
    }

    unsigned total = game_history_size(g);
    printf("\n--- Historico Recente de Jogadas (%u registradas) ---\n", total);
    if (total == 0) {
        printf("  (nenhuma jogada registrada ainda)\n");
        return;
    }

    unsigned limit = (total < max_entries) ? total : max_entries;
    GameHistoryEntry entries[32];
    if (limit > 32) {
        limit = 32;
    }

    unsigned count = game_get_recent_history(g, entries, limit);
    Player human = game_player(g, PLAYER_HUMAN);
    Player bot = game_player(g, PLAYER_BOT);
    int hidden = (game_hand_mode(g) == HAND_MAO_DE_FERRO && !game_is_hand_over(g));
    char buf[UI_CARD_BUF_SIZE];

    for (unsigned i = 0; i < count; i++) {
        const char *who = (entries[i].player == PLAYER_HUMAN)
                              ? player_name(human)
                              : player_name(bot);
        format_card(&entries[i].card, buf, sizeof(buf), hidden);
        printf("  #%u (Vaza %u) - %s: %s\n",
               i + 1, entries[i].trick, who, buf);
    }
}

void ui_print_message(const char *msg) {
    if (msg != NULL) {
        printf("%s\n", msg);
    }
}
