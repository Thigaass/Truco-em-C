#ifndef GAME_H
#define GAME_H

typedef struct game *Game;

typedef enum {
    GAME_ERROR = -1,
    GAME_DRAW,
    GAME_HUMAN_WIN,
    GAME_BOT_WIN,
    GAME_PENDING
} GameResult;

Game game_create(const char *human_name);

void game_destroy(Game g);

int game_deal_cards(Game g);

int game_play_card(Game g, unsigned index);

GameResult game_resolve_round(Game g);

GameResult game_resolve_hand(Game g);

int game_is_over(Game g);

#endif
