/**
 * @file main.c
 * @brief Ponto de entrada base da aplicação Truco em C utilizando os TADs do projeto.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "card.h"
#include "deck.h"
#include "player.h"

#define HAND_SIZE 3
#define WINNING_SCORE 12
#define CARD_BUF_SIZE 32
#define INPUT_BUF_SIZE 64

/**
 * @brief Lê uma opção inteira da entrada padrão de forma segura.
 * @param option Ponteiro onde a opção lida será armazenada (-1 se a entrada for inválida).
 * @return 1 se uma linha foi lida (válida ou inválida), 0 em caso de EOF/erro de leitura.
 */
static int read_option(int *option) {
    char line[INPUT_BUF_SIZE];

    if (option == NULL) {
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

    if (sscanf(line, "%d", option) != 1) {
        *option = -1;
    }

    return 1;
}

/**
 * @brief Limpa as mãos, reinicia e embaralha o baralho e distribui HAND_SIZE cartas alternadas.
 * @param deck Baralho da partida.
 * @param p1 Primeiro jogador.
 * @param p2 Segundo jogador.
 * @return 1 em caso de sucesso, 0 em caso de erro.
 */
static int deal_hands(Deck deck, Player p1, Player p2) {
    if (deck == NULL || p1 == NULL || p2 == NULL) {
        return 0;
    }

    player_clear_hand(p1);
    player_clear_hand(p2);

    if (!deck_reset(deck) || !deck_shuffle(deck)) {
        return 0;
    }

    for (int i = 0; i < HAND_SIZE; i++) {
        Player targets[2] = {p1, p2};
        for (int t = 0; t < 2; t++) {
            Card *card = deck_draw(deck);
            if (card == NULL) {
                return 0;
            }
            if (!player_receive_card(targets[t], card)) {
                card_destroy(card);
                return 0;
            }
        }
    }

    return 1;
}

/**
 * @brief Exibe as cartas atualmente na mão de um jogador.
 * @param p Jogador cuja mão será exibida.
 */
static void print_hand(Player p) {
    char buf[CARD_BUF_SIZE];
    unsigned count;

    if (p == NULL) {
        return;
    }

    count = player_hand_size(p);
    printf("\nMao de %s (%u cartas):\n", player_name(p), count);

    for (unsigned i = 0; i < count; i++) {
        const Card *card = player_get_card(p, i);
        if (card != NULL && card_to_string(card, buf, sizeof(buf))) {
            printf("  [%u] %s%s\n", i + 1, buf, card_is_manilha(card) ? " (manilha)" : "");
        } else {
            printf("  [%u] ?\n", i + 1);
        }
    }
}

/**
 * @brief Exibe o placar atual da partida entre os dois jogadores.
 * @param p1 Primeiro jogador.
 * @param p2 Segundo jogador.
 */
static void print_scoreboard(Player p1, Player p2) {
    if (p1 == NULL || p2 == NULL) {
        return;
    }

    printf("\n=== Placar (ate %d pontos) ===\n", WINNING_SCORE);
    printf("  %s: %u | %s: %u\n",
           player_name(p1), player_score(p1),
           player_name(p2), player_score(p2));
}

/**
 * @brief Executa a base de inicializacao de uma partida utilizando os TADs Deck e Player.
 * @param deck Baralho da partida.
 * @param human Jogador humano.
 * @param bot Jogador controlado por IA.
 */
static void run_match_base(Deck deck, Player human, Player bot) {
    player_reset_score(human);
    player_reset_score(bot);

    if (!deal_hands(deck, human, bot)) {
        fprintf(stderr, "Erro ao distribuir cartas para a partida.\n");
        return;
    }

    print_scoreboard(human, bot);
    print_hand(human);
    printf("\nCartas na mao de %s: %u\n", player_name(bot), player_hand_size(bot));
    printf("Cartas restantes no baralho: %u\n", deck_remaining(deck));

    /*
     * TODO: Integrar os modulos game.h e ui.h para executar o loop completo da partida
     * (controle de vazas, pedidos de truco/aumentos, cartas na mesa via List e historico via Stack).
     */
    printf("\n[Base da partida inicializada via TADs - loop completo pendente de game.h/ui.h]\n");
}

int main(void) {
    int exit_code = EXIT_SUCCESS;
    Deck deck = NULL;
    Player human = NULL;
    Player bot = NULL;
    int option = -1;

    srand((unsigned)time(NULL));

    deck = deck_create();
    human = player_create("Jogador", PLAYER_HUMAN);
    bot = player_create("Bot", PLAYER_BOT);

    if (deck == NULL || human == NULL || bot == NULL) {
        fprintf(stderr, "Erro: falha ao inicializar os TADs do jogo.\n");
        exit_code = EXIT_FAILURE;
        goto cleanup;
    }

    printf("=== Truco em C ===\n");

    for (;;) {
        printf("\nMenu:\n");
        printf("  1 - Iniciar nova partida\n");
        printf("  0 - Sair\n");
        printf("Escolha uma opcao: ");

        if (!read_option(&option)) {
            printf("\nEntrada encerrada. Saindo.\n");
            break;
        }

        if (option == 1) {
            run_match_base(deck, human, bot);
        } else if (option == 0) {
            printf("Encerrando o jogo.\n");
            break;
        } else {
            printf("Opcao invalida. Digite 1 ou 0.\n");
        }
    }

cleanup:
    player_destroy(human);
    player_destroy(bot);
    deck_destroy(deck);
    return exit_code;
}
