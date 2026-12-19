/**
 * @file bot_ai.h
 * @brief Interface pública da inteligência artificial adaptativa do bot (traduzida de BotAI.gd).
 */
#ifndef BOT_AI_H
#define BOT_AI_H

#include "card.h"
#include "player.h"

/** Tipo opaco do módulo de IA do bot. */
typedef struct bot_ai *BotAI;

/** Perfil tático sorteado para o bot em cada mão. */
typedef enum {
    BOT_STYLE_BALANCED = 0, /**< Estilo equilibrado (padrão) */
    BOT_STYLE_AGGRESSIVE,   /**< Estilo agressivo (pressiona com mais frequência) */
    BOT_STYLE_CAUTIOUS,     /**< Estilo cauteloso (exige mão mais forte) */
    BOT_STYLE_TRICKSTER     /**< Estilo malandro (blefa e arma armadilhas com mais frequência) */
} BotHandStyle;

/** Snapshot do estado atual da vaza, mão e placar usado nas decisões do bot. */
typedef struct bot_ai_state {
    unsigned trick_index;     /**< Índice 0-based da vaza atual (0, 1 ou 2) */
    unsigned cards_on_table;  /**< Quantidade de cartas na mesa nesta vaza (0, 1 ou 2) */
    int human_started_trick;  /**< 1 se o humano abriu a vaza atual, 0 caso contrário */
    int table_card_value;     /**< Valor (1..14) da carta do humano na mesa, ou 0 */
    int bot_table_card_value; /**< Valor (1..14) da carta do bot na mesa, ou 0 */
    unsigned human_tricks;    /**< Vazas vencidas pelo humano na mão atual */
    unsigned bot_tricks;      /**< Vazas vencidas pelo bot na mão atual */
    unsigned draw_tricks;     /**< Vazas empatadas na mão atual */
    int first_trick_winner;   /**< Vencedor da 1ª vaza: 0 = empate/indefinido, 1 = humano, 2 = bot */
    unsigned human_score;     /**< Pontuação atual do humano na partida */
    unsigned bot_score;       /**< Pontuação atual do bot na partida */
    unsigned current_stake;   /**< Pontos em disputa na mão (1, 3, 6, 9 ou 12) */
    unsigned truco_level;     /**< Nível atual de truco (0 = normal, 1 = truco, 2 = 6, 3 = 9, 4 = 12) */
    int last_truco_caller;    /**< Último autor de pedido de truco: 0 = ninguém, 1 = humano, 2 = bot */
    int bot_already_played;   /**< 1 se este bot já jogou carta na vaza atual, 0 caso contrário */
    int has_pending_opponents; /**< 1 se ainda há adversário por jogar nesta vaza (modo 4J) */
    int has_pending_ally;     /**< 1 se o parceiro ainda vai jogar nesta vaza (modo 4J) */
} BotAIState;

/**
 * @brief Cria uma nova instância de estado/memória da IA do bot.
 * @return Novo objeto BotAI, ou NULL em caso de falha de alocação.
 */
BotAI bot_ai_create(void);

/**
 * @brief Libera a memória alocada para a IA do bot.
 * @param ai Instância a destruir (NULL é ignorado).
 */
void bot_ai_destroy(BotAI ai);

/**
 * @brief Reinicia a memória de partida e o estado de mão da IA.
 * @param ai Instância de BotAI (NULL é ignorado).
 */
void bot_ai_reset_match(BotAI ai);

/**
 * @brief Prepara a IA para uma nova mão e sorteia o estilo tático da mão.
 * @param ai Instância de BotAI (NULL é ignorado).
 */
void bot_ai_start_new_hand(BotAI ai);

/**
 * @brief Registra o valor (1..14) de uma carta jogada pelo humano na mão atual.
 * @param ai Instância de BotAI (NULL é ignorado).
 * @param card_value Valor da carta na escala 1..14.
 */
void bot_ai_register_player_card(BotAI ai, int card_value);

/**
 * @brief Registra o valor (1..14) de uma carta jogada pelo bot na mão atual.
 * @param ai Instância de BotAI (NULL é ignorado).
 * @param card_value Valor da carta na escala 1..14.
 */
void bot_ai_register_bot_card(BotAI ai, int card_value);

/**
 * @brief Registra que o jogador humano pediu truco/aumento na mão atual.
 * @param ai Instância de BotAI (NULL é ignorado).
 */
void bot_ai_register_player_truco(BotAI ai);

/**
 * @brief Registra um poder especial utilizado pelo humano (compatibilidade com BotAI.gd).
 * @param ai Instância de BotAI (NULL é ignorado).
 * @param power Código do poder utilizado (0 quando não aplicável).
 */
void bot_ai_register_player_power(BotAI ai, int power);

/**
 * @brief Atualiza a memória de blefe do bot ao final de uma mão.
 * @param ai Instância de BotAI (NULL é ignorado).
 * @param human_won Diferente de zero se o jogador humano venceu a mão.
 * @param was_fold Diferente de zero se a mão terminou por fuga/desistência.
 */
void bot_ai_register_hand_end(BotAI ai, int human_won, int was_fold);

/**
 * @brief Converte uma carta do baralho para a escala 1..14 usada pelas heurísticas da IA.
 * @param card Carta a converter.
 * @return Valor entre 1 (4 comum) e 14 (Zap), ou 0 se card for NULL/inválida.
 */
int bot_ai_card_value(const Card *card);

/**
 * @brief Escolhe o índice (0-based) da carta que o bot deve jogar na vaza atual.
 * @param ai Instância de BotAI.
 * @param bot_values Vetor com os valores (1..14) das cartas atualmente na mão do bot.
 * @param bot_count Quantidade de cartas em bot_values.
 * @param state Estado atual da vaza/mão.
 * @return Índice escolhido em [0, bot_count - 1], ou 0 se parâmetros inválidos.
 */
unsigned bot_ai_choose_card_index(BotAI ai, const int *bot_values, unsigned bot_count,
                                  const BotAIState *state);

/**
 * @brief Calcula a força estimada da mão atual do bot no intervalo [0.0, 1.0].
 * @param ai Instância de BotAI.
 * @param bot_values Vetor com os valores (1..14) das cartas na mão do bot.
 * @param bot_count Quantidade de cartas em bot_values.
 * @param state Estado atual da vaza/mão.
 * @return Força normalizada entre 0.0 e 1.0.
 */
float bot_ai_evaluate_hand(BotAI ai, const int *bot_values, unsigned bot_count,
                           const BotAIState *state);

/**
 * @brief Calcula o nível atual de suspeita de blefe do jogador humano em [-0.25, 0.55].
 * @param ai Instância de BotAI.
 * @param state Estado atual da vaza/mão.
 * @return Índice de suspeita de blefe.
 */
float bot_ai_bluff_suspicion(BotAI ai, const BotAIState *state);

/**
 * @brief Decide se o bot deve pedir truco ou aumento no momento atual.
 * @param ai Instância de BotAI.
 * @param bot_values Vetor com os valores (1..14) das cartas na mão do bot.
 * @param bot_count Quantidade de cartas em bot_values.
 * @param state Estado atual da vaza/mão/placar.
 * @return 1 para pedir truco/aumento, 0 caso contrário.
 */
int bot_ai_decide_request_truco(BotAI ai, const int *bot_values, unsigned bot_count,
                                const BotAIState *state);

/**
 * @brief Decide a resposta do bot a um pedido de truco/aumento feito pelo humano.
 * @param ai Instância de BotAI.
 * @param bot_values Vetor com os valores (1..14) das cartas na mão do bot.
 * @param bot_count Quantidade de cartas em bot_values.
 * @param state Estado atual da vaza/mão/placar.
 * @param next_level Nível proposto pelo pedido (1 = truco, 2 = 6, 3 = 9, 4 = 12).
 * @return TRUCO_FOLD, TRUCO_ACCEPT ou TRUCO_RAISE.
 */
TrucoDecision bot_ai_decide_truco_response(BotAI ai, const int *bot_values, unsigned bot_count,
                                           const BotAIState *state, int next_level);

/**
 * @brief Decide se o bot aceita jogar a mão de 11 valendo 3 pontos.
 * @param ai Instância de BotAI.
 * @param bot_values Vetor com os valores (1..14) das cartas na mão do bot.
 * @param bot_count Quantidade de cartas em bot_values.
 * @param state Estado atual da mão/placar.
 * @return 1 para aceitar jogar, 0 para correr.
 */
int bot_ai_decide_mao_de_11(BotAI ai, const int *bot_values, unsigned bot_count,
                            const BotAIState *state);

#endif
