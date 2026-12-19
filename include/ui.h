/**
 * @file ui.h
 * @brief Interface pública do módulo de interface em terminal do Truco em C.
 */
#ifndef UI_H
#define UI_H

#include "card.h"
#include "game.h"
#include "player.h"

/**
 * @brief Lê um número inteiro da entrada padrão de forma segura.
 * @param value Ponteiro que recebe o valor lido (-1 se a entrada não for numérica).
 * @return 1 se uma linha foi lida, 0 em caso de EOF/erro ou ponteiro nulo.
 */
int ui_read_int(int *value);

/**
 * @brief Exibe o cabeçalho inicial da aplicação.
 */
void ui_print_banner(void);

/**
 * @brief Exibe o menu principal e lê a opção escolhida pelo usuário.
 * @return 1 (Mesa 2 jogadores), 2 (Mesa 4 jogadores), 3 (Ver regras), 0 (Sair ou EOF).
 */
int ui_prompt_menu(void);

/**
 * @brief Exibe um resumo das regras e manilhas do Truco Mineiro adotadas.
 */
void ui_print_rules(void);

/**
 * @brief Exibe o placar atual da partida entre humano e bot.
 * @param g Jogo.
 */
void ui_print_scoreboard(Game g);

/**
 * @brief Exibe a mesa visual com todas as cartas jogadas na vaza atual.
 * @param g Jogo.
 */
void ui_print_table(Game g);

/**
 * @brief Exibe o estado completo da mão atual (placar, vaza, aposta, mesa e cartas).
 * @param g Jogo.
 */
void ui_print_hand_state(Game g);

/**
 * @brief Pergunta ao jogador humano se deseja jogar ou correr na mão de 11.
 * @param g Jogo.
 * @return 1 para jogar valendo 3 pontos, 0 para correr, -1 em caso de EOF.
 */
int ui_prompt_mao_de_11(Game g);

/**
 * @brief Solicita a próxima ação do jogador humano em seu turno.
 * @param g Jogo.
 * @param can_truco Diferente de zero se o humano puder pedir Truco/aumento agora.
 * @param card_index_out Recebe o índice 0-based da carta quando o retorno for 1.
 * @return 1 (jogar carta), 2 (pedir Truco/aumento), 3 (ver histórico), 0 (sair/EOF).
 */
int ui_prompt_human_action(Game g, int can_truco, int *card_index_out);

/**
 * @brief Solicita a resposta do jogador humano a um pedido de Truco ou aumento do bot.
 * @param g Jogo.
 * @param proposed_stake Valor proposto pela aposta (3, 6, 9 ou 12).
 * @param can_raise Diferente de zero se ainda for possível pedir aumento sobre proposed_stake.
 * @return TRUCO_ACCEPT, TRUCO_FOLD ou TRUCO_RAISE (retorna TRUCO_FOLD em EOF).
 */
TrucoDecision ui_prompt_truco_response(Game g, unsigned proposed_stake, int can_raise);

/**
 * @brief Informa no terminal a carta jogada por um participante.
 * @param player_name Nome do jogador.
 * @param card Carta jogada.
 * @param hidden Diferente de zero para ocultar o valor (mão de ferro).
 */
void ui_print_card_played(const char *player_name, const Card *card, int hidden);

/**
 * @brief Exibe o resultado de uma vaza concluída.
 * @param g Jogo.
 * @param trick_num Número da vaza (1 a 3).
 * @param result Resultado da vaza.
 */
void ui_print_round_result(Game g, unsigned trick_num, GameResult result);

/**
 * @brief Exibe o resultado da mão encerrada e os pontos atribuídos.
 * @param g Jogo.
 * @param result Resultado da mão.
 * @param points_awarded Pontos concedidos ao vencedor (0 em caso de empate).
 * @param by_fold Diferente de zero se a mão terminou por desistência/correr.
 */
void ui_print_hand_result(Game g, GameResult result, unsigned points_awarded, int by_fold);

/**
 * @brief Exibe o vencedor final da partida e o placar definitivo.
 * @param g Jogo.
 */
void ui_print_match_result(Game g);

/**
 * @brief Exibe até max_entries jogadas recentes registradas na pilha de histórico.
 * @param g Jogo.
 * @param max_entries Limite máximo de jogadas exibidas.
 */
void ui_print_history(Game g, unsigned max_entries);

/**
 * @brief Exibe uma mensagem informativa no terminal.
 * @param msg Texto da mensagem (NULL é ignorado).
 */
void ui_print_message(const char *msg);

#endif
