#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ui.h"

#define UI_INPUT_BUF_SIZE 64
#define UI_CARD_BUF_SIZE 32
#define TABLE_INNER_W 64
#define UI_CARD_W 9
#define UI_CARD_H 5
#define HAND_CARD_GAP 4
#define MENU_INNER_W 56

/* ANSI escape sequences (standard C11 \033) */
#define ANSI_RESET   "\033[0m"
#define ANSI_BOLD    "\033[1m"
#define ANSI_DIM     "\033[2m"
#define ANSI_RED     "\033[1;31m"
#define ANSI_WHITE   "\033[1;37m"
#define ANSI_YELLOW  "\033[1;33m"
#define ANSI_GREEN   "\033[32m"
#define ANSI_BGREEN  "\033[1;32m"
#define ANSI_CYAN    "\033[1;36m"
#define ANSI_MAGENTA "\033[1;35m"
#define ANSI_GRAY    "\033[90m"

static void print_repeat(const char *s, int count) {
    for (int i = 0; i < count; i++) {
        fputs(s, stdout);
    }
}

static void print_spaces(int count) {
    for (int i = 0; i < count; i++) {
        putchar(' ');
    }
}

static const char *suit_symbol(Suit suit) {
    switch (suit) {
        case SUIT_DIAMONDS: return "♦";
        case SUIT_SPADES:   return "♠";
        case SUIT_HEARTS:   return "♥";
        case SUIT_CLUBS:    return "♣";
        default:            return "?";
    }
}

static const char *suit_color(Suit suit) {
    switch (suit) {
        case SUIT_DIAMONDS:
        case SUIT_HEARTS:
            return ANSI_RED;
        case SUIT_SPADES:
        case SUIT_CLUBS:
            return ANSI_WHITE;
        default:
            return ANSI_WHITE;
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
        case HAND_MAO_DE_FERRO: return "Mao de Ferro";
        default:                return "Normal";
    }
}

static void format_team_label(Game g, unsigned team, char *buf, size_t buf_size) {
    if (game_mode(g) == GAME_MODE_4P) {
        if (team == 0u) {
            snprintf(buf, buf_size, "Dupla 1 (%s & %s)",
                     player_name(game_player_at(g, 0)),
                     player_name(game_player_at(g, 2)));
        } else {
            snprintf(buf, buf_size, "Dupla 2 (%s & %s)",
                     player_name(game_player_at(g, 1)),
                     player_name(game_player_at(g, 3)));
        }
    } else {
        Player p = game_player_at(g, team == 0u ? 0u : 1u);
        snprintf(buf, buf_size, "%s", p != NULL ? player_name(p) : "?");
    }
}

static void print_box_border(const char *color, const char *left, const char *fill,
                             const char *right, int inner_w) {
    fputs(color, stdout);
    fputs(left, stdout);
    print_repeat(fill, inner_w);
    fputs(right, stdout);
    fputs(ANSI_RESET "\n", stdout);
}

static void print_box_line_centered_ex(const char *border_color, const char *side,
                                       const char *text_color, const char *ascii_text,
                                       int inner_w) {
    int len = (int)strlen(ascii_text);
    if (len > inner_w) {
        len = inner_w;
    }
    int pad_left = (inner_w - len) / 2;
    int pad_right = inner_w - len - pad_left;

    printf("%s%s%s", border_color, side, ANSI_RESET);
    print_spaces(pad_left);
    printf("%s%.*s%s", text_color, len, ascii_text, ANSI_RESET);
    print_spaces(pad_right);
    printf("%s%s%s\n", border_color, side, ANSI_RESET);
}

static void print_box_line_centered(const char *border_color, const char *text_color,
                                    const char *ascii_text, int inner_w) {
    print_box_line_centered_ex(border_color, "│", text_color, ascii_text, inner_w);
}

static void print_dbox_line_centered(const char *border_color, const char *text_color,
                                     const char *ascii_text, int inner_w) {
    print_box_line_centered_ex(border_color, "║", text_color, ascii_text, inner_w);
}

static void print_box_line_left_ex(const char *border_color, const char *side,
                                   const char *text_color, const char *ascii_text,
                                   int inner_w) {
    int len = (int)strlen(ascii_text);
    if (len > inner_w) {
        len = inner_w;
    }
    int pad_right = inner_w - len;

    printf("%s%s%s%s%.*s%s", border_color, side, ANSI_RESET, text_color, len, ascii_text, ANSI_RESET);
    print_spaces(pad_right);
    printf("%s%s%s\n", border_color, side, ANSI_RESET);
}

static void print_box_line_left(const char *border_color, const char *text_color,
                                const char *ascii_text, int inner_w) {
    print_box_line_left_ex(border_color, "│", text_color, ascii_text, inner_w);
}

static void print_dbox_line_left(const char *border_color, const char *text_color,
                                 const char *ascii_text, int inner_w) {
    print_box_line_left_ex(border_color, "║", text_color, ascii_text, inner_w);
}

static void print_table_rule_centered(const char *border_color, const char *line_color,
                                      int rule_w, int inner_w) {
    int pad_left = (inner_w - rule_w) / 2;
    int pad_right = inner_w - rule_w - pad_left;

    printf("%s│%s", border_color, ANSI_RESET);
    print_spaces(pad_left);
    fputs(line_color, stdout);
    print_repeat("─", rule_w);
    fputs(ANSI_RESET, stdout);
    print_spaces(pad_right);
    printf("%s│%s\n", border_color, ANSI_RESET);
}

static void print_score_bar(unsigned score, unsigned max_score, const char *fill_color) {
    if (score > max_score) {
        score = max_score;
    }
    fputs(fill_color, stdout);
    for (unsigned i = 0; i < score; i++) {
        fputs("█", stdout);
    }
    fputs(ANSI_GRAY, stdout);
    for (unsigned i = score; i < max_score; i++) {
        fputs("░", stdout);
    }
    fputs(ANSI_RESET, stdout);
}

/* Prints exactly 9 display columns for a card row (0..4). */
static void print_card_row(const Card *card, int hidden, int row) {
    if (card == NULL) {
        fputs(ANSI_GRAY, stdout);
        switch (row) {
            case 0: fputs("┌ · · · ┐", stdout); break;
            case 1: fputs("·       ·", stdout); break;
            case 2: fputs("·  ...  ·", stdout); break;
            case 3: fputs("·       ·", stdout); break;
            case 4: fputs("└ · · · ┘", stdout); break;
            default: print_spaces(UI_CARD_W); break;
        }
        fputs(ANSI_RESET, stdout);
        return;
    }

    if (hidden) {
        fputs(ANSI_DIM ANSI_CYAN, stdout);
        switch (row) {
            case 0: fputs("╭───────╮", stdout); break;
            case 1: fputs("│░░░░░░░│", stdout); break;
            case 2: fputs("│░░ ? ░░│", stdout); break;
            case 3: fputs("│░░░░░░░│", stdout); break;
            case 4: fputs("╰───────╯", stdout); break;
            default: print_spaces(UI_CARD_W); break;
        }
        fputs(ANSI_RESET, stdout);
        return;
    }

    const char *rank = card_rank_name(card->rank);
    const char *sym = suit_symbol(card->suit);
    const char *scol = suit_color(card->suit);

    if (card_is_manilha(card)) {
        switch (row) {
            case 0:
                printf("%s╔═══════╗%s", ANSI_YELLOW, ANSI_RESET);
                break;
            case 1:
                printf("%s║%s%s %s★%s    %s║%s",
                       ANSI_YELLOW, scol, rank, ANSI_YELLOW, ANSI_RESET,
                       ANSI_YELLOW, ANSI_RESET);
                break;
            case 2:
                printf("%s║%s   %s%s%s   %s║%s",
                       ANSI_YELLOW, ANSI_RESET, scol, sym, ANSI_RESET,
                       ANSI_YELLOW, ANSI_RESET);
                break;
            case 3:
                printf("%s║%s    %s★%s %s%s%s║%s",
                       ANSI_YELLOW, ANSI_RESET, ANSI_YELLOW, ANSI_RESET,
                       scol, rank, ANSI_YELLOW, ANSI_RESET);
                break;
            case 4:
                printf("%s╚═══════╝%s", ANSI_YELLOW, ANSI_RESET);
                break;
            default:
                print_spaces(UI_CARD_W);
                break;
        }
        return;
    }

    switch (row) {
        case 0:
            printf("%s╭───────╮%s", scol, ANSI_RESET);
            break;
        case 1:
            printf("%s│%s%s%s      %s│%s", scol, scol, rank, ANSI_RESET, scol, ANSI_RESET);
            break;
        case 2:
            printf("%s│%s   %s%s%s   %s│%s", scol, ANSI_RESET, scol, sym, ANSI_RESET, scol, ANSI_RESET);
            break;
        case 3:
            printf("%s│%s      %s%s%s│%s", scol, ANSI_RESET, scol, rank, scol, ANSI_RESET);
            break;
        case 4:
            printf("%s╰───────╯%s", scol, ANSI_RESET);
            break;
        default:
            print_spaces(UI_CARD_W);
            break;
    }
}

static void print_card_badge(const Card *card, int hidden) {
    if (hidden) {
        printf("%s[??]%s", ANSI_DIM ANSI_CYAN, ANSI_RESET);
        return;
    }
    if (card == NULL) {
        printf("[?]");
        return;
    }
    const char *rank = card_rank_name(card->rank);
    const char *sym = suit_symbol(card->suit);
    const char *scol = suit_color(card->suit);

    if (card_is_manilha(card)) {
        printf("%s[%s%s%s%s%s %s★ MANILHA%s%s]%s",
               ANSI_YELLOW, scol, rank, sym, ANSI_RESET, ANSI_YELLOW,
               ANSI_YELLOW, ANSI_RESET, ANSI_YELLOW, ANSI_RESET);
    } else {
        printf("%s[%s%s%s]%s", scol, rank, sym, ANSI_RESET, ANSI_RESET);
    }
}

static void print_hand_cards(Player p, int hidden, int show_indices) {
    if (p == NULL) {
        return;
    }

    unsigned count = player_hand_size(p);
    if (count == 0) {
        printf("  %s(sem cartas)%s\n", ANSI_GRAY, ANSI_RESET);
        return;
    }

    for (int row = 0; row < UI_CARD_H; row++) {
        fputs("  ", stdout);
        for (unsigned i = 0; i < count; i++) {
            if (i > 0) {
                print_spaces(HAND_CARD_GAP);
            }
            print_card_row(player_get_card(p, i), hidden, row);
        }
        putchar('\n');
    }

    if (show_indices) {
        fputs("  ", stdout);
        for (unsigned i = 0; i < count; i++) {
            const Card *c = player_get_card(p, i);
            int is_m = (!hidden && card_is_manilha(c));
            if (i > 0) {
                print_spaces(HAND_CARD_GAP);
            }
            if (is_m) {
                printf(" %s[%u] ★%s   ", ANSI_YELLOW, i + 1, ANSI_RESET);
            } else {
                printf("   %s[%u]%s   ", ANSI_CYAN, i + 1, ANSI_RESET);
            }
        }
        putchar('\n');
    }
}

static int format_pips(unsigned count, char *buf, size_t buf_size) {
    size_t pos = 0;
    if (buf_size == 0) {
        return 0;
    }
    buf[0] = '\0';
    for (unsigned i = 0; i < count && pos + 3 < buf_size; i++) {
        memcpy(buf + pos, "[#]", 3);
        pos += 3;
    }
    buf[pos] = '\0';
    return (int)pos;
}

static void print_centered_card_in_table(const Card *card, int hidden) {
    int pad_left = (TABLE_INNER_W - UI_CARD_W) / 2;
    int pad_right = TABLE_INNER_W - UI_CARD_W - pad_left;

    for (int row = 0; row < UI_CARD_H; row++) {
        printf("%s│%s", ANSI_GREEN, ANSI_RESET);
        print_spaces(pad_left);
        print_card_row(card, hidden, row);
        print_spaces(pad_right);
        printf("%s│%s\n", ANSI_GREEN, ANSI_RESET);
    }
}

static void print_seat_label_centered(Player p, int show_pips, const char *color) {
    if (p == NULL) {
        return;
    }
    char label[64];
    char pips[16];
    if (show_pips) {
        format_pips(player_hand_size(p), pips, sizeof(pips));
        if (pips[0] != '\0') {
            snprintf(label, sizeof(label), "%s  %s", player_name(p), pips);
        } else {
            snprintf(label, sizeof(label), "%s (0)", player_name(p));
        }
    } else {
        snprintf(label, sizeof(label), "%s (Voce)", player_name(p));
    }
    print_box_line_centered(ANSI_GREEN, color, label, TABLE_INNER_W);
}

static void print_side_labels(Player left_p, Player right_p) {
    char left_buf[32];
    char right_buf[32];
    char lpips[16];
    char rpips[16];

    format_pips(player_hand_size(left_p), lpips, sizeof(lpips));
    format_pips(player_hand_size(right_p), rpips, sizeof(rpips));

    if (lpips[0] != '\0') {
        snprintf(left_buf, sizeof(left_buf), "%s %s", player_name(left_p), lpips);
    } else {
        snprintf(left_buf, sizeof(left_buf), "%s (0)", player_name(left_p));
    }

    if (rpips[0] != '\0') {
        snprintf(right_buf, sizeof(right_buf), "%s %s", rpips, player_name(right_p));
    } else {
        snprintf(right_buf, sizeof(right_buf), "(0) %s", player_name(right_p));
    }

    int left_len = (int)strlen(left_buf);
    int right_len = (int)strlen(right_buf);
    int margin = 2;
    int middle_gap = TABLE_INNER_W - margin * 2 - left_len - right_len;
    if (middle_gap < 1) {
        middle_gap = 1;
    }

    printf("%s│%s", ANSI_GREEN, ANSI_RESET);
    print_spaces(margin);
    printf("%s%s%s", ANSI_CYAN, left_buf, ANSI_RESET);
    print_spaces(middle_gap);
    printf("%s%s%s", ANSI_CYAN, right_buf, ANSI_RESET);
    print_spaces(margin);
    printf("%s│%s\n", ANSI_GREEN, ANSI_RESET);
}

static void print_center_panel_row(Game g, int row) {
    char line[32];
    const int panel_w = 26;

    if (row == 1) {
        snprintf(line, sizeof(line), "Vaza %u/3", game_current_trick(g));
        int len = (int)strlen(line);
        int pl = (panel_w - len) / 2;
        int pr = panel_w - len - pl;
        print_spaces(pl);
        printf("%s%s%s", ANSI_BGREEN, line, ANSI_RESET);
        print_spaces(pr);
    } else if (row == 2) {
        print_spaces(3);
        fputs(ANSI_GRAY, stdout);
        print_repeat("─", 20);
        fputs(ANSI_RESET, stdout);
        print_spaces(3);
    } else if (row == 3) {
        snprintf(line, sizeof(line), "Valendo: %u pt(s)", game_stake(g));
        int len = (int)strlen(line);
        int pl = (panel_w - len) / 2;
        int pr = panel_w - len - pl;
        print_spaces(pl);
        printf("%s%s%s", ANSI_YELLOW, line, ANSI_RESET);
        print_spaces(pr);
    } else {
        print_spaces(panel_w);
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

    char *endptr = NULL;
    errno = 0;
    long parsed = strtol(line, &endptr, 10);
    if (errno == ERANGE || parsed < INT_MIN || parsed > INT_MAX || endptr == line) {
        *value = -1;
    } else {
        while (isspace((unsigned char)*endptr)) {
            endptr++;
        }
        *value = (*endptr == '\0') ? (int)parsed : -1;
    }

    return 1;
}

void ui_print_banner(void) {
    putchar('\n');
    print_box_border(ANSI_BGREEN, "╔", "═", "╗", MENU_INNER_W);
    print_dbox_line_centered(ANSI_BGREEN, ANSI_YELLOW, "TRUCO MINEIRO EM C", MENU_INNER_W);

    /* Decorative colored suits line (13 cols centered in 56) */
    printf("%s║%s", ANSI_BGREEN, ANSI_RESET);
    print_spaces(21);
    printf("%s♣%s   %s♥%s   %s♠%s   %s♦%s",
           ANSI_WHITE, ANSI_RESET, ANSI_RED, ANSI_RESET,
           ANSI_WHITE, ANSI_RESET, ANSI_RED, ANSI_RESET);
    print_spaces(22);
    printf("%s║%s\n", ANSI_BGREEN, ANSI_RESET);

    print_dbox_line_centered(ANSI_BGREEN, ANSI_GRAY, "1x1 Individual  |  2x2 em Duplas", MENU_INNER_W);
    print_box_border(ANSI_BGREEN, "╚", "═", "╝", MENU_INNER_W);
}

int ui_prompt_menu(void) {
    int option = -1;

    for (;;) {
        putchar('\n');
        print_box_border(ANSI_CYAN, "╭", "─", "╮", MENU_INNER_W);
        print_box_line_centered(ANSI_CYAN, ANSI_BOLD ANSI_WHITE, "MENU PRINCIPAL", MENU_INNER_W);
        print_box_border(ANSI_CYAN, "├", "─", "┤", MENU_INNER_W);
        print_box_line_left(ANSI_CYAN, ANSI_WHITE,  "  [1] Mesa de 2 jogadores (1x1 vs Bot)", MENU_INNER_W);
        print_box_line_left(ANSI_CYAN, ANSI_BGREEN, "  [2] Mesa de 4 jogadores (2x2 em duplas)", MENU_INNER_W);
        print_box_line_left(ANSI_CYAN, ANSI_YELLOW, "  [3] Ver regras e manilhas", MENU_INNER_W);
        print_box_line_left(ANSI_CYAN, ANSI_GRAY,   "  [0] Sair", MENU_INNER_W);
        print_box_border(ANSI_CYAN, "╰", "─", "╯", MENU_INNER_W);
        printf("%sEscolha uma opcao: %s", ANSI_CYAN, ANSI_RESET);

        if (!ui_read_int(&option)) {
            printf("\nEntrada encerrada. Saindo.\n");
            return 0;
        }

        if (option >= 0 && option <= 3) {
            return option;
        }

        printf("%sOpcao invalida. Digite 1, 2, 3 ou 0.%s\n", ANSI_RED, ANSI_RESET);
    }
}

void ui_print_rules(void) {
    putchar('\n');
    print_box_border(ANSI_YELLOW, "╭", "─", "╮", TABLE_INNER_W);
    print_box_line_centered(ANSI_YELLOW, ANSI_YELLOW, "REGRAS DO TRUCO MINEIRO", TABLE_INNER_W);
    print_box_border(ANSI_YELLOW, "├", "─", "┤", TABLE_INNER_W);
    print_box_line_left(ANSI_YELLOW, ANSI_WHITE, "  - Mesas: 2 jogadores (1x1) ou 4 jogadores (2x2 em duplas).", TABLE_INNER_W);
    print_box_line_left(ANSI_YELLOW, ANSI_WHITE, "  - Duplas (4J): Jogador & Parceiro vs Bot 1 & Bot 2.", TABLE_INNER_W);
    print_box_line_left(ANSI_YELLOW, ANSI_WHITE, "  - Sentido horario: Jogador -> Bot 1 -> Parceiro -> Bot 2.", TABLE_INNER_W);
    print_box_line_left(ANSI_YELLOW, ANSI_WHITE, "  - Baralho de 40 cartas: 4, 5, 6, 7, Q, J, K, A, 2, 3.", TABLE_INNER_W);
    print_box_border(ANSI_YELLOW, "├", "─", "┤", TABLE_INNER_W);
    print_box_line_left(ANSI_YELLOW, ANSI_YELLOW, "  Manilhas fixas (da mais forte para a mais fraca):", TABLE_INNER_W);

    printf("%s│%s      1. %s4♣%s  Zap (4 de Paus)", ANSI_YELLOW, ANSI_RESET, ANSI_WHITE, ANSI_RESET);
    print_spaces(TABLE_INNER_W - 29);
    printf("%s│%s\n", ANSI_YELLOW, ANSI_RESET);

    printf("%s│%s      2. %s7♥%s  7 de Copas", ANSI_YELLOW, ANSI_RESET, ANSI_RED, ANSI_RESET);
    print_spaces(TABLE_INNER_W - 24);
    printf("%s│%s\n", ANSI_YELLOW, ANSI_RESET);

    printf("%s│%s      3. %sA♠%s  Espadilha (As de Espadas)", ANSI_YELLOW, ANSI_RESET, ANSI_WHITE, ANSI_RESET);
    print_spaces(TABLE_INNER_W - 39);
    printf("%s│%s\n", ANSI_YELLOW, ANSI_RESET);

    printf("%s│%s      4. %s7♦%s  7 de Ouros", ANSI_YELLOW, ANSI_RESET, ANSI_RED, ANSI_RESET);
    print_spaces(TABLE_INNER_W - 24);
    printf("%s│%s\n", ANSI_YELLOW, ANSI_RESET);

    print_box_border(ANSI_YELLOW, "├", "─", "┤", TABLE_INNER_W);
    char line[80];
    snprintf(line, sizeof(line), "  - Melhor de 3 vazas | Partida ate %d pts (1->3->6->9->12).", GAME_WINNING_SCORE);
    print_box_line_left(ANSI_YELLOW, ANSI_WHITE, line, TABLE_INNER_W);
    print_box_line_left(ANSI_YELLOW, ANSI_WHITE, "  - Mao de 11: decide se joga valendo 3 pontos.", TABLE_INNER_W);
    print_box_line_left(ANSI_YELLOW, ANSI_WHITE, "  - Mao de Ferro (11x11): mao oculta, valendo 1 ponto.", TABLE_INNER_W);
    print_box_border(ANSI_YELLOW, "╰", "─", "╯", TABLE_INNER_W);
}

void ui_print_scoreboard(Game g) {
    if (g == NULL) {
        return;
    }

    char team0[96];
    char team1[96];
    format_team_label(g, 0u, team0, sizeof(team0));
    format_team_label(g, 1u, team1, sizeof(team1));

    unsigned s0 = game_team_score(g, 0u);
    unsigned s1 = game_team_score(g, 1u);
    unsigned t0 = game_tricks_won(g, PLAYER_HUMAN);
    unsigned t1 = game_tricks_won(g, PLAYER_BOT);

    putchar('\n');
    print_box_border(ANSI_CYAN, "╭", "─", "╮", TABLE_INNER_W);

    char header[80];
    snprintf(header, sizeof(header), "PLACAR (ate %d pts)  |  %s  |  Valendo: %u pt(s)",
             GAME_WINNING_SCORE, mode_label(game_hand_mode(g)), game_stake(g));
    print_box_line_centered(ANSI_CYAN, ANSI_BOLD ANSI_WHITE, header, TABLE_INNER_W);
    print_box_border(ANSI_CYAN, "├", "─", "┤", TABLE_INNER_W);

    /* Team 0 row: "  " + name (padded to 30) + " " + 12-pip bar + " " + "XX pts  V:X" */
    char t0_info[32];
    snprintf(t0_info, sizeof(t0_info), " %2u pts  V:%u", s0, t0);
    int name0_len = (int)strlen(team0);
    if (name0_len > 30) name0_len = 30;
    printf("%s│%s  %s%-30.*s%s ", ANSI_CYAN, ANSI_RESET, ANSI_BGREEN, name0_len, team0, ANSI_RESET);
    print_score_bar(s0, GAME_WINNING_SCORE, ANSI_BGREEN);
    printf("%s%s%s", ANSI_WHITE, t0_info, ANSI_RESET);
    int used0 = 2 + 30 + 1 + GAME_WINNING_SCORE + (int)strlen(t0_info);
    print_spaces(TABLE_INNER_W - used0);
    printf("%s│%s\n", ANSI_CYAN, ANSI_RESET);

    /* Team 1 row */
    char t1_info[32];
    snprintf(t1_info, sizeof(t1_info), " %2u pts  V:%u", s1, t1);
    int name1_len = (int)strlen(team1);
    if (name1_len > 30) name1_len = 30;
    printf("%s│%s  %s%-30.*s%s ", ANSI_CYAN, ANSI_RESET, ANSI_RED, name1_len, team1, ANSI_RESET);
    print_score_bar(s1, GAME_WINNING_SCORE, ANSI_RED);
    printf("%s%s%s", ANSI_WHITE, t1_info, ANSI_RESET);
    int used1 = 2 + 30 + 1 + GAME_WINNING_SCORE + (int)strlen(t1_info);
    print_spaces(TABLE_INNER_W - used1);
    printf("%s│%s\n", ANSI_CYAN, ANSI_RESET);

    print_box_border(ANSI_CYAN, "╰", "─", "╯", TABLE_INNER_W);
}

void ui_print_table(Game g) {
    if (g == NULL) {
        return;
    }

    int hidden = 0;
    int is_4p = (game_mode(g) == GAME_MODE_4P);
    const Card *seat_card[GAME_MAX_PLAYERS] = {NULL, NULL, NULL, NULL};

    unsigned table_count = game_table_size(g);
    for (unsigned i = 0; i < table_count; i++) {
        unsigned seat = 0;
        const Card *c = game_table_card_at(g, i, &seat);
        if (seat < GAME_MAX_PLAYERS) {
            seat_card[seat] = c;
        }
    }

    print_box_border(ANSI_GREEN, "┌", "─", "┐", TABLE_INNER_W);

    if (is_4p) {
        /* North: Parceiro (seat 2) */
        print_seat_label_centered(game_player_at(g, 2u), 1, ANSI_BGREEN);
        print_centered_card_in_table(seat_card[2], hidden);

        print_box_line_centered(ANSI_GREEN, ANSI_GRAY, "", TABLE_INNER_W);

        /* West (Bot 1, seat 1) & East (Bot 2, seat 3) + center panel */
        print_side_labels(game_player_at(g, 1u), game_player_at(g, 3u));
        for (int row = 0; row < UI_CARD_H; row++) {
            printf("%s│%s    ", ANSI_GREEN, ANSI_RESET);
            print_card_row(seat_card[1], hidden, row);
            print_spaces(6);
            print_center_panel_row(g, row);
            print_spaces(6);
            print_card_row(seat_card[3], hidden, row);
            printf("    %s│%s\n", ANSI_GREEN, ANSI_RESET);
        }

        print_box_line_centered(ANSI_GREEN, ANSI_GRAY, "", TABLE_INNER_W);

        /* South: Human (seat 0) */
        print_centered_card_in_table(seat_card[0], hidden);
        print_seat_label_centered(game_player_at(g, 0u), 0, ANSI_BGREEN);
    } else {
        /* Top: Bot (seat 1) */
        print_seat_label_centered(game_player_at(g, 1u), 1, ANSI_RED);
        print_centered_card_in_table(seat_card[1], hidden);

        char mid[64];
        snprintf(mid, sizeof(mid), "Vaza %u/3   |   Valendo: %u pt(s)",
                 game_current_trick(g), game_stake(g));
        print_table_rule_centered(ANSI_GREEN, ANSI_GRAY, 40, TABLE_INNER_W);
        print_box_line_centered(ANSI_GREEN, ANSI_YELLOW, mid, TABLE_INNER_W);
        print_table_rule_centered(ANSI_GREEN, ANSI_GRAY, 40, TABLE_INNER_W);

        /* Bottom: Human (seat 0) */
        print_centered_card_in_table(seat_card[0], hidden);
        print_seat_label_centered(game_player_at(g, 0u), 0, ANSI_BGREEN);
    }

    print_box_border(ANSI_GREEN, "└", "─", "┘", TABLE_INNER_W);
}

void ui_print_hand_state(Game g) {
    if (g == NULL) {
        return;
    }

    int hidden = (game_hand_mode(g) == HAND_MAO_DE_FERRO);
    Player human = game_player_at(g, 0u);

    ui_print_scoreboard(g);
    ui_print_table(g);

    printf("\n%s  Sua mao (%u carta(s)):%s\n",
           ANSI_BOLD ANSI_WHITE, player_hand_size(human), ANSI_RESET);
    print_hand_cards(human, hidden, 1);
}

int ui_prompt_mao_de_11(Game g) {
    if (g == NULL) {
        return -1;
    }

    Player human = game_player_at(g, 0u);
    int is_4p = (game_mode(g) == GAME_MODE_4P);

    ui_print_scoreboard(g);
    putchar('\n');
    print_box_border(ANSI_YELLOW, "╔", "═", "╗", TABLE_INNER_W);
    print_dbox_line_centered(ANSI_YELLOW, ANSI_YELLOW, "MAO DE 11!", TABLE_INNER_W);
    if (is_4p) {
        print_dbox_line_centered(ANSI_YELLOW, ANSI_WHITE,
                                 "Sua dupla atingiu 11 pts! Veja suas cartas e as do parceiro.",
                                 TABLE_INNER_W);
    } else {
        print_dbox_line_centered(ANSI_YELLOW, ANSI_WHITE,
                                 "Voce atingiu 11 pts! Veja suas cartas e decida.",
                                 TABLE_INNER_W);
    }
    print_box_border(ANSI_YELLOW, "╚", "═", "╝", TABLE_INNER_W);

    printf("\n%s  Suas cartas:%s\n", ANSI_BGREEN, ANSI_RESET);
    print_hand_cards(human, 0, 1);

    if (is_4p) {
        Player partner = game_player_at(g, 2u);
        if (partner != NULL) {
            printf("\n%s  Cartas de %s:%s\n", ANSI_CYAN, player_name(partner), ANSI_RESET);
            print_hand_cards(partner, 0, 0);
        }
    }

    for (;;) {
        int option = -1;
        putchar('\n');
        print_box_border(ANSI_YELLOW, "╭", "─", "╮", MENU_INNER_W);
        print_box_line_left(ANSI_YELLOW, ANSI_BGREEN, "  [1] Jogar (mao passa a valer 3 pontos)", MENU_INNER_W);
        if (is_4p) {
            print_box_line_left(ANSI_YELLOW, ANSI_RED, "  [0] Correr (Dupla 2 ganha 1 ponto)", MENU_INNER_W);
        } else {
            print_box_line_left(ANSI_YELLOW, ANSI_RED, "  [0] Correr (Bot ganha 1 ponto)", MENU_INNER_W);
        }
        print_box_border(ANSI_YELLOW, "╰", "─", "╯", MENU_INNER_W);
        printf("%sEscolha: %s", ANSI_YELLOW, ANSI_RESET);

        if (!ui_read_int(&option)) {
            printf("\nEntrada encerrada.\n");
            return -1;
        }
        if (option == 0 || option == 1) {
            return option;
        }
        printf("%sOpcao invalida. Digite 1 ou 0.%s\n", ANSI_RED, ANSI_RESET);
    }
}

int ui_prompt_human_action(Game g, int can_truco, int *card_index_out) {
    if (g == NULL || card_index_out == NULL) {
        return 0;
    }

    unsigned hand_count = player_hand_size(game_player_at(g, 0u));
    unsigned next_stake = game_next_stake(game_stake(g));
    char opt[80];

    for (;;) {
        int option = -1;
        putchar('\n');
        print_box_border(ANSI_CYAN, "╭", "─", "╮", MENU_INNER_W);
        print_box_line_centered(ANSI_CYAN, ANSI_BOLD ANSI_WHITE, "SUA VEZ - OPCOES DA MESA", MENU_INNER_W);
        print_box_border(ANSI_CYAN, "├", "─", "┤", MENU_INNER_W);
        if (hand_count > 0) {
            snprintf(opt, sizeof(opt), "  [1..%u] Jogar carta da mao", hand_count);
            print_box_line_left(ANSI_CYAN, ANSI_WHITE, opt, MENU_INNER_W);
        }
        if (can_truco && next_stake > 0) {
            snprintf(opt, sizeof(opt), "  [4]    Pedir %s", truco_call_label(next_stake));
            print_box_line_left(ANSI_CYAN, ANSI_YELLOW, opt, MENU_INNER_W);
        }
        snprintf(opt, sizeof(opt), "  [5]    Ver historico de jogadas (%u)", game_history_size(g));
        print_box_line_left(ANSI_CYAN, ANSI_CYAN, opt, MENU_INNER_W);
        print_box_line_left(ANSI_CYAN, ANSI_GRAY, "  [0]    Voltar ao menu / Abandonar partida", MENU_INNER_W);
        print_box_border(ANSI_CYAN, "╰", "─", "╯", MENU_INNER_W);
        printf("%sEscolha: %s", ANSI_CYAN, ANSI_RESET);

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

        printf("%sOpcao invalida.%s\n", ANSI_RED, ANSI_RESET);
    }
}

TrucoDecision ui_prompt_truco_response(Game g, unsigned proposed_stake, int can_raise) {
    if (g == NULL) {
        return TRUCO_FOLD;
    }

    unsigned req_seat = game_truco_requester_seat(g);
    Player requester = game_player_at(g, req_seat);
    const char *req_name = (requester != NULL) ? player_name(requester) : "Oponente";
    unsigned raise_stake = game_next_stake(proposed_stake);
    char opp_label[96];
    char line[160];

    format_team_label(g, 1u, opp_label, sizeof(opp_label));
    ui_print_hand_state(g);

    putchar('\n');
    print_box_border(ANSI_MAGENTA, "╔", "═", "╗", MENU_INNER_W);
    snprintf(line, sizeof(line), "%s pediu %s!", req_name, truco_call_label(proposed_stake));
    print_dbox_line_centered(ANSI_MAGENTA, ANSI_YELLOW, line, MENU_INNER_W);
    print_box_border(ANSI_MAGENTA, "╠", "═", "╣", MENU_INNER_W);

    for (;;) {
        int option = -1;
        snprintf(line, sizeof(line), "  [1] Aceitar (vale %u pontos)", proposed_stake);
        print_dbox_line_left(ANSI_MAGENTA, ANSI_BGREEN, line, MENU_INNER_W);
        snprintf(line, sizeof(line), "  [2] Correr (%s +%u pt(s))", opp_label, game_stake(g));
        print_dbox_line_left(ANSI_MAGENTA, ANSI_RED, line, MENU_INNER_W);
        if (can_raise && raise_stake > 0) {
            snprintf(line, sizeof(line), "  [3] Aumentar para %s", truco_call_label(raise_stake));
            print_dbox_line_left(ANSI_MAGENTA, ANSI_YELLOW, line, MENU_INNER_W);
        }
        print_box_border(ANSI_MAGENTA, "╚", "═", "╝", MENU_INNER_W);
        printf("%sEscolha: %s", ANSI_MAGENTA, ANSI_RESET);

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

        printf("%sOpcao invalida.%s\n", ANSI_RED, ANSI_RESET);
        print_box_border(ANSI_MAGENTA, "╔", "═", "╗", MENU_INNER_W);
    }
}

void ui_print_card_played(const char *player_name_str, const Card *card, int hidden) {
    printf("  %s▸ %s%s jogou ", ANSI_CYAN, ANSI_BOLD ANSI_WHITE,
           player_name_str != NULL ? player_name_str : "Jogador");
    fputs(ANSI_RESET, stdout);
    print_card_badge(card, hidden);
    putchar('\n');
}

void ui_print_round_result(Game g, unsigned trick_num, GameResult result) {
    if (g == NULL) {
        return;
    }

    char team0[96];
    char team1[96];
    char line[128];
    format_team_label(g, 0u, team0, sizeof(team0));
    format_team_label(g, 1u, team1, sizeof(team1));

    putchar('\n');
    print_box_border(ANSI_CYAN, "╭", "─", "╮", MENU_INNER_W);
    snprintf(line, sizeof(line), "RESULTADO DA VAZA %u", trick_num);
    print_box_line_centered(ANSI_CYAN, ANSI_BOLD ANSI_WHITE, line, MENU_INNER_W);
    if (result == GAME_HUMAN_WIN) {
        if (game_mode(g) == GAME_MODE_4P) {
            Player winner = game_player_at(g, game_current_seat(g));
            snprintf(line, sizeof(line), "%s venceu (%s)!", team0,
                     winner != NULL ? player_name(winner) : "");
        } else {
            snprintf(line, sizeof(line), "%s venceu a vaza!", team0);
        }
        print_box_line_centered(ANSI_CYAN, ANSI_BGREEN, line, MENU_INNER_W);
    } else if (result == GAME_BOT_WIN) {
        if (game_mode(g) == GAME_MODE_4P) {
            Player winner = game_player_at(g, game_current_seat(g));
            snprintf(line, sizeof(line), "%s venceu (%s)!", team1,
                     winner != NULL ? player_name(winner) : "");
        } else {
            snprintf(line, sizeof(line), "%s venceu a vaza!", team1);
        }
        print_box_line_centered(ANSI_CYAN, ANSI_RED, line, MENU_INNER_W);
    } else if (result == GAME_DRAW) {
        print_box_line_centered(ANSI_CYAN, ANSI_YELLOW, "Vaza empatada (cangou)!", MENU_INNER_W);
    } else {
        print_box_line_centered(ANSI_CYAN, ANSI_RED, "Erro ao resolver a vaza.", MENU_INNER_W);
    }
    print_box_border(ANSI_CYAN, "╰", "─", "╯", MENU_INNER_W);
}

void ui_print_hand_result(Game g, GameResult result, unsigned points_awarded, int by_fold) {
    if (g == NULL) {
        return;
    }

    char team0[96];
    char team1[96];
    char line[128];
    format_team_label(g, 0u, team0, sizeof(team0));
    format_team_label(g, 1u, team1, sizeof(team1));

    putchar('\n');
    print_box_border(ANSI_YELLOW, "╔", "═", "╗", TABLE_INNER_W);
    print_dbox_line_centered(ANSI_YELLOW, ANSI_YELLOW, "FIM DA MAO", TABLE_INNER_W);
    if (result == GAME_HUMAN_WIN) {
        snprintf(line, sizeof(line), "%s venceu%s (+%u pt(s))!",
                 team0, by_fold ? " por desistencia" : "", points_awarded);
        print_dbox_line_centered(ANSI_YELLOW, ANSI_BGREEN, line, TABLE_INNER_W);
    } else if (result == GAME_BOT_WIN) {
        snprintf(line, sizeof(line), "%s venceu%s (+%u pt(s))!",
                 team1, by_fold ? " por desistencia" : "", points_awarded);
        print_dbox_line_centered(ANSI_YELLOW, ANSI_RED, line, TABLE_INNER_W);
    } else if (result == GAME_DRAW) {
        print_dbox_line_centered(ANSI_YELLOW, ANSI_WHITE,
                                 "Mao empatada! Nenhum ponto atribuido.", TABLE_INNER_W);
    }
    print_box_border(ANSI_YELLOW, "╚", "═", "╝", TABLE_INNER_W);
    ui_print_scoreboard(g);
}

void ui_print_match_result(Game g) {
    if (g == NULL) {
        return;
    }

    char team0[96];
    char team1[96];
    char line[128];
    format_team_label(g, 0u, team0, sizeof(team0));
    format_team_label(g, 1u, team1, sizeof(team1));
    GameResult winner = game_match_winner(g);

    putchar('\n');
    print_box_border(ANSI_YELLOW, "╔", "═", "╗", TABLE_INNER_W);
    print_dbox_line_centered(ANSI_YELLOW, ANSI_YELLOW, "FIM DE PARTIDA", TABLE_INNER_W);
    print_box_border(ANSI_YELLOW, "╠", "═", "╣", TABLE_INNER_W);
    if (winner == GAME_HUMAN_WIN) {
        snprintf(line, sizeof(line), "PARABENS! %s venceu a partida!", team0);
        print_dbox_line_centered(ANSI_YELLOW, ANSI_BGREEN, line, TABLE_INNER_W);
    } else if (winner == GAME_BOT_WIN) {
        snprintf(line, sizeof(line), "%s venceu a partida!", team1);
        print_dbox_line_centered(ANSI_YELLOW, ANSI_RED, line, TABLE_INNER_W);
    }
    snprintf(line, sizeof(line), "Placar final: %u x %u",
             game_team_score(g, 0u), game_team_score(g, 1u));
    print_dbox_line_centered(ANSI_YELLOW, ANSI_WHITE, line, TABLE_INNER_W);
    print_box_border(ANSI_YELLOW, "╚", "═", "╝", TABLE_INNER_W);
}

void ui_print_history(Game g, unsigned max_entries) {
    if (g == NULL || max_entries == 0) {
        return;
    }

    unsigned total = game_history_size(g);
    char header[80];
    snprintf(header, sizeof(header), "HISTORICO RECENTE DE JOGADAS (%u registradas)", total);

    putchar('\n');
    print_box_border(ANSI_CYAN, "╭", "─", "╮", MENU_INNER_W);
    print_box_line_centered(ANSI_CYAN, ANSI_CYAN, header, MENU_INNER_W);
    print_box_border(ANSI_CYAN, "├", "─", "┤", MENU_INNER_W);

    if (total == 0) {
        print_box_line_centered(ANSI_CYAN, ANSI_GRAY, "(nenhuma jogada registrada ainda)", MENU_INNER_W);
        print_box_border(ANSI_CYAN, "╰", "─", "╯", MENU_INNER_W);
        return;
    }

    unsigned limit = (total < max_entries) ? total : max_entries;
    GameHistoryEntry entries[32];
    if (limit > 32) {
        limit = 32;
    }

    unsigned count = game_get_recent_history(g, entries, limit);
    int hidden = 0;

    for (unsigned i = 0; i < count; i++) {
        Player p = game_player_at(g, entries[i].seat);
        const char *who = (p != NULL) ? player_name(p) : "?";
        /* "  #XX (Vaza X) " (15) + name (10) + " " (1) = 26 cols; badge is 4 or 14 cols */
        int badge_w = hidden ? 4 : (card_is_manilha(&entries[i].card) ? 14 : 4);
        int pad_r = MENU_INNER_W - 26 - badge_w;
        if (pad_r < 0) pad_r = 0;
        printf("%s│%s  %s#%02u%s (Vaza %u) %-10.10s ",
               ANSI_CYAN, ANSI_RESET, ANSI_GRAY, i + 1, ANSI_RESET,
               entries[i].trick, who);
        print_card_badge(&entries[i].card, hidden);
        print_spaces(pad_r);
        printf("%s│%s\n", ANSI_CYAN, ANSI_RESET);
    }
    print_box_border(ANSI_CYAN, "╰", "─", "╯", MENU_INNER_W);
}

void ui_print_message(const char *msg) {
    if (msg != NULL) {
        printf("%s%s%s\n", ANSI_YELLOW, msg, ANSI_RESET);
    }
}
