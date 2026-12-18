#include <stdlib.h>
#include "game.h"
#include "deck.h"
#include "player.h"
#include "list.h"
#include "stack.h"

struct game {
    Deck baralho;
    Player jogador_humano;
    Player computador;
    List cartas_na_mesa;
    Stack historico_de_jogadas;
    PlayerType quem_joga;
    unsigned vaza_atual;
    unsigned vazas_vencidas_humano;
    unsigned vazas_vencidas_computador;
    GameResult vencedor_primeira_vaza;
    int mao_finalizada;
};

Game game_create(const char *human_name)
{
  Game g = malloc (sizeof(*g));
  if (g == NULL) return NULL;
  g->baralho = deck_create();
  g->jogador_humano = player_create(human_name,PLAYER_HUMAN);
  g->computador = player_create("Bot", PLAYER_BOT);
  g->cartas_na_mesa = list_create();
  g->historico_de_jogadas = stack_create();
  if (g->baralho == NULL || g->jogador_humano == NULL || g->computador == NULL || g->cartas_na_mesa == NULL || g->historico_de_jogadas == NULL){
    deck_destroy(g->baralho);
    player_destroy(g->jogador_humano);
    player_destroy(g->computador);
    list_destroy(g->cartas_na_mesa);
    stack_destroy(g->historico_de_jogadas);
    free(g);
    return NULL;
  }
  g->quem_joga = PLAYER_HUMAN;
  g->vaza_atual = 1;
  g->vazas_vencidas_humano = 0;
  g->vazas_vencidas_computador = 0;
  g->vencedor_primeira_vaza = GAME_PENDING;
  g->mao_finalizada = 1;
  return g;
}

void game_destroy (Game g){
  if (g == NULL) return;
  void *element;
  while (list_remove_begin(g->cartas_na_mesa, &element))
    {
        card_destroy(element);
    }
  while (stack_pop(g->historico_de_jogadas, &element))
    {
        card_destroy(element);
    }
    deck_destroy(g->baralho);
    player_destroy(g->jogador_humano);
    player_destroy(g->computador);
    list_destroy(g->cartas_na_mesa);
    stack_destroy(g->historico_de_jogadas);
    free(g);
}

int game_deal_cards(Game g){
  if (g == NULL || game_is_over(g)) return 0;
  if (list_size(g->cartas_na_mesa) > 0) return 0;
  if (!g->mao_finalizada) return 0;
  if (!deck_reset(g->baralho)) return 0;
  if (!deck_shuffle(g->baralho)) return 0;
  player_clear_hand(g->jogador_humano);
  player_clear_hand(g->computador);
  for (int i = 0; i < 3; i++){
    Card *d = deck_draw(g->baralho);
    
    if (d == NULL) return 0;
    
    if  (!player_receive_card(g->jogador_humano, d))
    {
      card_destroy(d);
      return 0;
    }
    
    d = deck_draw(g->baralho);
    
    if (d == NULL) return 0;
    
    if  (!player_receive_card(g->computador, d))
    {
      card_destroy(d);
      return 0;
    }
  }
  g->vaza_atual = 1;
  g->vazas_vencidas_humano = 0;
  g->vazas_vencidas_computador = 0;
  g->vencedor_primeira_vaza = GAME_PENDING;
  g->mao_finalizada = 0;
  return 1;
}
int game_play_card(Game g, unsigned index){
  if (g == NULL || g->mao_finalizada || game_is_over(g)) return 0;

  Player jogador_atual;

  if (g->quem_joga == PLAYER_HUMAN)
    jogador_atual = g->jogador_humano;
  else
    jogador_atual = g->computador;

  if (list_size(g->cartas_na_mesa) >= 2) return 0;
  
  Card *carta = player_play_card(jogador_atual, index);
  if (carta == NULL) return 0;
  if (!list_insert_end(g->cartas_na_mesa, carta)){
    if (!player_receive_card(jogador_atual, carta)) card_destroy(carta);
    return 0;
  }
  Card *copia = card_create(carta->rank, carta->suit);
  if (copia != NULL){
    if (!stack_push(g->historico_de_jogadas, copia)) card_destroy(copia);
  }
  if (g->quem_joga == PLAYER_HUMAN) g->quem_joga = PLAYER_BOT;
  else g->quem_joga = PLAYER_HUMAN;
  return 1;
}
GameResult game_resolve_round(Game g){
  if (g == NULL || list_size(g->cartas_na_mesa) != 2) return GAME_ERROR;

  void *carta1, *carta2;
  if (!list_front(g->cartas_na_mesa, &carta1)) return GAME_ERROR;
  if (!list_back(g->cartas_na_mesa, &carta2)) return GAME_ERROR;
  int resultado = card_compare(carta1, carta2);
  
  GameResult vencedor = GAME_ERROR;
  
  if (resultado == 0) vencedor = GAME_DRAW;
  else if (resultado == 1 && g->quem_joga == PLAYER_HUMAN) vencedor = GAME_HUMAN_WIN;
  else if (resultado == 1 && g->quem_joga == PLAYER_BOT) vencedor = GAME_BOT_WIN;
  else if (resultado == -1 && g->quem_joga == PLAYER_BOT) vencedor = GAME_HUMAN_WIN;
  else if (resultado == -1 && g->quem_joga == PLAYER_HUMAN) vencedor = GAME_BOT_WIN;

  if (vencedor == GAME_HUMAN_WIN) {
    g->vazas_vencidas_humano++;
    g->quem_joga = PLAYER_HUMAN;
  }
  else if (vencedor == GAME_BOT_WIN) {
    g->vazas_vencidas_computador++;
    g->quem_joga = PLAYER_BOT;
  }
  while(list_remove_begin(g->cartas_na_mesa, &carta1)) {
    card_destroy(carta1);
  }
  if (g->vaza_atual == 1) g->vencedor_primeira_vaza = vencedor;
  g->vaza_atual++;
  return vencedor;
}

GameResult game_resolve_hand(Game g) {
  if (g == NULL) return GAME_ERROR;
  GameResult vencedor = GAME_PENDING;
  if (g->vazas_vencidas_humano == 2) vencedor = GAME_HUMAN_WIN;
  else if (g->vazas_vencidas_computador == 2) vencedor = GAME_BOT_WIN;
  else if (g->vaza_atual == 3) {
    if (g->vazas_vencidas_humano == 1 && g->vazas_vencidas_computador == 0) vencedor = GAME_HUMAN_WIN;
    else if (g->vazas_vencidas_computador == 1 && g->vazas_vencidas_humano == 0) vencedor = GAME_BOT_WIN;
  }
  else if (g->vaza_atual == 4) {
    if (g->vazas_vencidas_humano > g->vazas_vencidas_computador) vencedor = GAME_HUMAN_WIN;
    else if (g->vazas_vencidas_computador > g->vazas_vencidas_humano) vencedor = GAME_BOT_WIN;
    else vencedor = g->vencedor_primeira_vaza;
  }
  if (!g->mao_finalizada && vencedor != GAME_PENDING) {
    if (vencedor == GAME_HUMAN_WIN) player_add_score(g->jogador_humano, 1);
    else if (vencedor == GAME_BOT_WIN) player_add_score(g->computador, 1);
    g->mao_finalizada = 1;
}
  return vencedor;
}
int game_is_over(Game g) {
  if (g == NULL) return 0;
  if (player_score(g->jogador_humano) >= 12 || player_score(g->computador) >= 12) return 1;
  return 0;
}
















  
