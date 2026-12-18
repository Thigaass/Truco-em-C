/**
 * @file main.c
 * @brief Ponto de entrada da aplicação Truco em C integrando os módulos Game e UI.
 */
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include "card.h"
#include "game.h"
#include "player.h"
#include "ui.h"

#define HISTORY_DISPLAY_LIMIT 10

static void resolve_truco_negotiation(Game g, PlayerType initial_requester) {
    if (!game_request_truco(g, initial_requester)) {
        ui_print_message("Nao e possivel pedir Truco ou aumento neste momento.");
        return;
    }

    if (initial_requester == PLAYER_HUMAN) {
        char msg[96];
        snprintf(msg, sizeof(msg), "\nVoce pediu aumento para %u pontos!",
                 game_pending_stake(g));
        ui_print_message(msg);
    }

    while (game_has_pending_truco(g)) {
        PlayerType requester = game_truco_requester(g);
        PlayerType responder = (requester == PLAYER_HUMAN) ? PLAYER_BOT : PLAYER_HUMAN;
        unsigned proposed = game_pending_stake(g);
        int can_raise = (proposed < GAME_WINNING_SCORE);
        TrucoDecision decision;

        if (responder == PLAYER_HUMAN) {
            decision = ui_prompt_truco_response(g, proposed, can_raise);
        } else {
            decision = game_bot_respond_truco(g);
            if (!can_raise && decision == TRUCO_RAISE) {
                decision = TRUCO_ACCEPT;
            }

            if (decision == TRUCO_FOLD) {
                ui_print_message("Bot correu do pedido!");
            } else if (decision == TRUCO_ACCEPT) {
                char msg[96];
                snprintf(msg, sizeof(msg), "Bot aceitou jogar valendo %u pontos!",
                         proposed);
                ui_print_message(msg);
            } else {
                char msg[96];
                snprintf(msg, sizeof(msg), "Bot pediu aumento para %u pontos!",
                         game_next_stake(proposed));
                ui_print_message(msg);
            }
        }

        if (!game_respond_truco(g, decision)) {
            break;
        }
    }

    if (game_is_hand_over(g)) {
        ui_print_hand_result(g, game_hand_winner(g), game_stake(g), 1);
    }
}

static int handle_mao_de_11(Game g) {
    if (!game_is_mao_de_11_pending(g)) {
        return 1;
    }

    PlayerType m11_player = game_mao_de_11_player(g);
    int accept = 0;

    if (m11_player == PLAYER_HUMAN) {
        int choice = ui_prompt_mao_de_11(g);
        if (choice < 0) {
            return 0;
        }
        accept = choice;
    } else {
        accept = game_bot_accepts_mao_de_11(g);
        if (accept) {
            ui_print_message("\n=== MAO DE 11 ===\nBot decidiu jogar valendo 3 pontos!");
        } else {
            ui_print_message("\n=== MAO DE 11 ===\nBot correu da mao de 11!");
        }
    }

    if (!game_respond_mao_de_11(g, accept)) {
        return 0;
    }

    if (!accept) {
        ui_print_hand_result(g, game_hand_winner(g), 1, 1);
    }
    return 1;
}

static void run_match(Game g) {
    game_reset(g);

    while (!game_is_over(g)) {
        if (!game_deal_cards(g)) {
            ui_print_message("Erro ao distribuir cartas para a mao.");
            return;
        }

        if (!handle_mao_de_11(g)) {
            return;
        }

        if (game_is_hand_over(g)) {
            continue;
        }

        if (game_hand_mode(g) == HAND_MAO_DE_FERRO) {
            ui_print_message("\n=== MAO DE FERRO (11 x 11) ===\nCartas ocultas valendo 1 ponto!");
        }

        while (!game_is_hand_over(g)) {
            int hidden = (game_hand_mode(g) == HAND_MAO_DE_FERRO);

            if (game_current_turn(g) == PLAYER_HUMAN) {
                ui_print_hand_state(g);

                int card_index = -1;
                int can_truco = game_can_request_truco(g, PLAYER_HUMAN);
                int action = ui_prompt_human_action(g, can_truco, &card_index);

                if (action == 0) {
                    ui_print_message("Partida encerrada pelo jogador.");
                    return;
                }
                if (action == 3) {
                    ui_print_history(g, HISTORY_DISPLAY_LIMIT);
                    continue;
                }
                if (action == 2) {
                    resolve_truco_negotiation(g, PLAYER_HUMAN);
                    if (feof(stdin)) {
                        return;
                    }
                    continue;
                }

                const Card *chosen = player_get_card(game_player(g, PLAYER_HUMAN),
                                                     (unsigned)card_index);
                Card played_copy;
                if (chosen != NULL) {
                    played_copy = *chosen;
                }
                if (!game_play_card(g, (unsigned)card_index)) {
                    ui_print_message("Jogada invalida. Tente novamente.");
                    continue;
                }
                if (chosen != NULL) {
                    ui_print_card_played(player_name(game_player(g, PLAYER_HUMAN)),
                                         &played_copy, hidden);
                }
            } else {
                Player bot = game_player(g, PLAYER_BOT);
                if (game_bot_wants_truco(g)) {
                    resolve_truco_negotiation(g, PLAYER_BOT);
                    if (feof(stdin)) {
                        return;
                    }
                    if (game_is_hand_over(g)) {
                        break;
                    }
                }

                Card bot_card;
                if (!game_play_bot_card(g, &bot_card)) {
                    ui_print_message("Erro interno: bot nao conseguiu jogar carta.");
                    return;
                }
                ui_print_card_played(player_name(bot), &bot_card, hidden);
            }

            if (game_table_size(g) == 2) {
                unsigned trick = game_current_trick(g);
                GameResult round_res = game_resolve_round(g);
                ui_print_round_result(g, trick, round_res);

                GameResult hand_res = game_resolve_hand(g);
                if (game_is_hand_over(g)) {
                    unsigned awarded = (hand_res == GAME_DRAW) ? 0 : game_stake(g);
                    ui_print_hand_result(g, hand_res, awarded, 0);
                }
            }
        }
    }

    if (game_is_over(g)) {
        ui_print_match_result(g);
    }
}

int main(void) {
    srand((unsigned)time(NULL));

    Game game = game_create("Jogador");
    if (game == NULL) {
        fprintf(stderr, "Erro: falha ao inicializar o motor do jogo.\n");
        return EXIT_FAILURE;
    }

    ui_print_banner();

    for (;;) {
        int option = ui_prompt_menu();
        if (option == 1) {
            run_match(game);
        } else if (option == 2) {
            ui_print_rules();
        } else {
            ui_print_message("Encerrando o jogo.");
            break;
        }
    }

    game_destroy(game);
    return EXIT_SUCCESS;
}
