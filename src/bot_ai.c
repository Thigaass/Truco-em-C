#include <stdlib.h>
#include <string.h>
#include "bot_ai.h"

#define MAX_SEEN_CARDS 8
#define MAX_HAND_CARDS 4

struct bot_ai {
    /* Memória da partida (persiste entre mãos) */
    int jogador_trucos_pedidos;
    int jogador_blefes_detectados;
    int jogador_maos_fortes_com_truco;
    float suspeita_blefe_base;

    /* Estado da mão atual */
    BotHandStyle estilo_mao;
    int bot_blefando_nesta_mao;
    int jogador_trucou_nesta_mao;
    int cartas_jogador_vistas[MAX_SEEN_CARDS];
    unsigned num_cartas_jogador_vistas;
    int cartas_bot_vistas[MAX_SEEN_CARDS];
    unsigned num_cartas_bot_vistas;
    int poder_jogador_usado;
};

static float randf_unit(void) {
    return (float)rand() / ((float)RAND_MAX + 1.0f);
}

static float randf_range_local(float lo, float hi) {
    return lo + randf_unit() * (hi - lo);
}

static int maxi_local(int a, int b) {
    return (a > b) ? a : b;
}

static float maxf_local(float a, float b) {
    return (a > b) ? a : b;
}

static int clampi_local(int v, int lo, int hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static float clampf_local(float v, float lo, float hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static int array_has_int(const int *arr, unsigned count, int target) {
    for (unsigned i = 0; i < count; i++) {
        if (arr[i] == target) {
            return 1;
        }
    }
    return 0;
}

static void sort_indices_by_value(const int *bot_values, unsigned bot_count,
                                  unsigned *indices_out) {
    for (unsigned i = 0; i < bot_count; i++) {
        indices_out[i] = i;
    }

    for (unsigned i = 1; i < bot_count; i++) {
        unsigned key = indices_out[i];
        int key_val = bot_values[key];
        unsigned j = i;
        while (j > 0 && bot_values[indices_out[j - 1]] > key_val) {
            indices_out[j] = indices_out[j - 1];
            j--;
        }
        indices_out[j] = key;
    }
}

static int max_value_excluding(const int *bot_values, unsigned bot_count,
                               unsigned excluded_idx) {
    int maior = 0;
    for (unsigned i = 0; i < bot_count; i++) {
        if (i != excluded_idx) {
            maior = maxi_local(maior, bot_values[i]);
        }
    }
    return maior;
}

static unsigned collect_bot_values(const int *bot_values, unsigned bot_count,
                                   const BotAIState *state, int *valores_out) {
    unsigned count = 0;
    unsigned limit = (bot_values != NULL)
                         ? ((bot_count > MAX_HAND_CARDS - 1) ? (MAX_HAND_CARDS - 1) : bot_count)
                         : 0;

    for (unsigned i = 0; i < limit; i++) {
        valores_out[count++] = bot_values[i];
    }

    if (state != NULL && state->bot_table_card_value > 0 && count < MAX_HAND_CARDS) {
        int open_2p = (state->cards_on_table == 1 && !state->human_started_trick);
        int live_played = (state->bot_already_played && !state->has_pending_ally &&
                           state->bot_table_card_value >= state->table_card_value);
        if (open_2p || live_played) {
            valores_out[count++] = state->bot_table_card_value;
        }
    }

    return count;
}

static int max_value_in(const int *valores, unsigned count) {
    int maior = 0;
    for (unsigned i = 0; i < count; i++) {
        maior = maxi_local(maior, valores[i]);
    }
    return maior;
}

static int count_unbeatable_cards(const struct bot_ai *ai, const int *valores_bot,
                                  unsigned count) {
    static const int manilhas[4] = {14, 13, 12, 11};
    int vistas[MAX_SEEN_CARDS * 2 + MAX_HAND_CARDS];
    unsigned v_count = 0;

    if (ai != NULL) {
        for (unsigned i = 0; i < ai->num_cartas_jogador_vistas; i++) {
            vistas[v_count++] = ai->cartas_jogador_vistas[i];
        }
        for (unsigned i = 0; i < ai->num_cartas_bot_vistas; i++) {
            vistas[v_count++] = ai->cartas_bot_vistas[i];
        }
    }
    for (unsigned i = 0; i < count; i++) {
        vistas[v_count++] = valores_bot[i];
    }

    int max_nao_vista = 10;
    for (unsigned i = 0; i < 4; i++) {
        if (!array_has_int(vistas, v_count, manilhas[i])) {
            max_nao_vista = manilhas[i];
            break;
        }
    }

    if (ai != NULL && ai->poder_jogador_usado == 1) {
        max_nao_vista += 1;
    }

    int imbativeis = 0;
    for (unsigned i = 0; i < count; i++) {
        if (valores_bot[i] > max_nao_vista) {
            imbativeis++;
        }
    }
    return imbativeis;
}

static int is_immediate_win(int maior_bruto, const BotAIState *state) {
    if (state == NULL || state->cards_on_table != 1 || state->has_pending_opponents) {
        return 0;
    }
    if (!state->human_started_trick && !state->bot_already_played) {
        return 0;
    }

    int effective_best = state->bot_already_played
                             ? state->bot_table_card_value
                             : maxi_local(maior_bruto, state->bot_table_card_value);

    unsigned vaza_atual = state->trick_index;
    int valor_mesa = state->table_card_value;
    unsigned w_count = state->human_tricks;
    unsigned l_count = state->bot_tricks;
    unsigned e_count = state->draw_tricks;
    int primeiramao = state->first_trick_winner;

    return (l_count == 1 && w_count == 0 && effective_best >= valor_mesa) ||
           (e_count == 1 && effective_best > valor_mesa) ||
           (vaza_atual == 2 &&
            (effective_best > valor_mesa ||
             (effective_best == valor_mesa && primeiramao == 2)));
}

static int has_guaranteed_win(const struct bot_ai *ai, const int *bot_values,
                              unsigned bot_count, const BotAIState *state) {
    int valores[MAX_HAND_CARDS];
    unsigned count = collect_bot_values(bot_values, bot_count, state, valores);
    if (count == 0) {
        return 0;
    }

    int maior_bruto = max_value_in(valores, count);
    if (is_immediate_win(maior_bruto, state)) {
        return 1;
    }

    unsigned vaza_atual = (state != NULL) ? state->trick_index : 0;
    unsigned l_count = (state != NULL) ? state->bot_tricks : 0;
    unsigned e_count = (state != NULL) ? state->draw_tricks : 0;
    int imbativeis = count_unbeatable_cards(ai, valores, count);

    if (imbativeis >= 2) {
        return 1;
    }
    if (imbativeis >= 1 && (l_count == 1 || e_count >= 1 || vaza_atual == 2)) {
        return 1;
    }
    return 0;
}

BotAI bot_ai_create(void) {
    BotAI ai = malloc(sizeof *ai);
    if (ai == NULL) {
        return NULL;
    }

    bot_ai_reset_match(ai);
    return ai;
}

void bot_ai_destroy(BotAI ai) {
    free(ai);
}

void bot_ai_reset_match(BotAI ai) {
    if (ai == NULL) {
        return;
    }

    ai->jogador_trucos_pedidos = 0;
    ai->jogador_blefes_detectados = 0;
    ai->jogador_maos_fortes_com_truco = 0;
    ai->suspeita_blefe_base = 0.0f;

    ai->estilo_mao = BOT_STYLE_BALANCED;
    ai->bot_blefando_nesta_mao = 0;
    ai->jogador_trucou_nesta_mao = 0;
    ai->num_cartas_jogador_vistas = 0;
    ai->num_cartas_bot_vistas = 0;
    ai->poder_jogador_usado = 0;
}

void bot_ai_start_new_hand(BotAI ai) {
    if (ai == NULL) {
        return;
    }

    ai->bot_blefando_nesta_mao = 0;
    ai->jogador_trucou_nesta_mao = 0;
    ai->num_cartas_jogador_vistas = 0;
    ai->num_cartas_bot_vistas = 0;
    ai->poder_jogador_usado = 0;

    float sorteio = randf_unit();
    if (sorteio < 0.45f) {
        ai->estilo_mao = BOT_STYLE_BALANCED;
    } else if (sorteio < 0.70f) {
        ai->estilo_mao = BOT_STYLE_AGGRESSIVE;
    } else if (sorteio < 0.85f) {
        ai->estilo_mao = BOT_STYLE_CAUTIOUS;
    } else {
        ai->estilo_mao = BOT_STYLE_TRICKSTER;
    }
}

void bot_ai_register_player_card(BotAI ai, int card_value) {
    if (ai == NULL || card_value <= 0) {
        return;
    }
    if (ai->num_cartas_jogador_vistas < MAX_SEEN_CARDS) {
        ai->cartas_jogador_vistas[ai->num_cartas_jogador_vistas++] = card_value;
    }
}

void bot_ai_register_bot_card(BotAI ai, int card_value) {
    if (ai == NULL || card_value <= 0) {
        return;
    }
    if (ai->num_cartas_bot_vistas < MAX_SEEN_CARDS) {
        ai->cartas_bot_vistas[ai->num_cartas_bot_vistas++] = card_value;
    }
}

void bot_ai_register_player_truco(BotAI ai) {
    if (ai == NULL) {
        return;
    }
    ai->jogador_trucou_nesta_mao = 1;
    ai->jogador_trucos_pedidos++;
}

void bot_ai_register_player_power(BotAI ai, int power) {
    if (ai == NULL) {
        return;
    }
    ai->poder_jogador_usado = power;
}

void bot_ai_register_hand_end(BotAI ai, int human_won, int was_fold) {
    if (ai == NULL) {
        return;
    }

    if (ai->jogador_trucou_nesta_mao && !was_fold && ai->num_cartas_jogador_vistas > 0) {
        int max_v = 0;
        for (unsigned i = 0; i < ai->num_cartas_jogador_vistas; i++) {
            max_v = maxi_local(max_v, ai->cartas_jogador_vistas[i]);
        }

        if (!human_won && max_v <= 8) {
            ai->jogador_blefes_detectados++;
        } else if (max_v >= 10) {
            ai->jogador_maos_fortes_com_truco++;
        }

        ai->suspeita_blefe_base = clampf_local(
            ((float)ai->jogador_blefes_detectados * 0.16f) -
                ((float)ai->jogador_maos_fortes_com_truco * 0.07f),
            -0.25f,
            0.45f);
    }
}

int bot_ai_card_value(const Card *card) {
    int s = card_strength(card);
    if (s < 0) {
        return 0;
    }
    return s + 1;
}

unsigned bot_ai_choose_card_index(BotAI ai, const int *bot_values, unsigned bot_count,
                                  const BotAIState *state) {
    if (bot_values == NULL || bot_count <= 1 || state == NULL) {
        return 0;
    }

    unsigned limit = (bot_count > 3) ? 3 : bot_count;
    unsigned indices_ordenados[3];
    sort_indices_by_value(bot_values, limit, indices_ordenados);

    unsigned vaza_atual = state->trick_index;
    unsigned cartas_na_vaza = state->cards_on_table;
    int valor_mesa = state->table_card_value;
    unsigned w_count = state->human_tricks;
    unsigned l_count = state->bot_tricks;
    unsigned e_count = state->draw_tricks;
    BotHandStyle estilo = (ai != NULL) ? ai->estilo_mao : BOT_STYLE_BALANCED;

    unsigned idx_min = indices_ordenados[0];
    unsigned idx_max = indices_ordenados[limit - 1];

    /* Bot respondendo à carta já jogada pelo jogador */
    if (cartas_na_vaza == 1) {
        int melhor_ganhadora = -1;
        int melhor_empate = -1;

        for (unsigned i = 0; i < limit; i++) {
            unsigned idx = indices_ordenados[i];
            int v = bot_values[idx];
            if (v > valor_mesa && melhor_ganhadora == -1) {
                melhor_ganhadora = (int)idx;
            } else if (v == valor_mesa && melhor_empate == -1) {
                melhor_empate = (int)idx;
            }
        }

        /* Bot já venceu 1 vaza: vencer ou empatar fecha a mão imediatamente */
        if (l_count == 1) {
            for (unsigned i = 0; i < limit; i++) {
                unsigned idx = indices_ordenados[i];
                if (bot_values[idx] >= valor_mesa) {
                    return idx;
                }
            }
            return idx_min;
        }

        /* 1ª vaza empatada: quem ganhar leva a mão */
        if (e_count == 1) {
            if (melhor_ganhadora != -1) {
                return (unsigned)melhor_ganhadora;
            }
            if (vaza_atual == 1 && melhor_empate != -1) {
                int melhor_restante = max_value_excluding(bot_values, limit,
                                                          (unsigned)melhor_empate);
                if (melhor_restante >= 8 || randf_unit() < 0.75f) {
                    return (unsigned)melhor_empate;
                }
            }
            return idx_min;
        }

        /* Jogador já venceu 1 vaza: empatar não serve, precisa superar */
        if (w_count == 1) {
            if (melhor_ganhadora != -1) {
                return (unsigned)melhor_ganhadora;
            }
            return idx_min;
        }

        /* 1ª vaza (0 x 0) */
        if (vaza_atual == 0) {
            /* Armadilha de melar a 1ª se tiver manilha forte na mão */
            if (melhor_empate != -1) {
                int maior_outro = max_value_excluding(bot_values, limit,
                                                      (unsigned)melhor_empate);
                if (maior_outro >= 12 && randf_unit() < 0.75f) {
                    return (unsigned)melhor_empate;
                }
            }

            /* Evitar queimar Zap/Copas em carta média/fraca se o resto for fraco */
            if (melhor_ganhadora != -1 &&
                bot_values[melhor_ganhadora] >= 13 && valor_mesa <= 10) {
                int maior_outro_sem_ganhadora = max_value_excluding(
                    bot_values, limit, (unsigned)melhor_ganhadora);
                if (maior_outro_sem_ganhadora <= 7) {
                    float chance_guardar =
                        (estilo == BOT_STYLE_TRICKSTER || estilo == BOT_STYLE_BALANCED)
                            ? 0.40f
                            : 0.15f;
                    if (randf_unit() < chance_guardar) {
                        return idx_min;
                    }
                }
            }

            if (melhor_ganhadora != -1) {
                return (unsigned)melhor_ganhadora;
            }
            if (melhor_empate != -1 &&
                max_value_excluding(bot_values, limit, (unsigned)melhor_empate) >= 9) {
                return (unsigned)melhor_empate;
            }
            return idx_min;
        }

        if (melhor_ganhadora != -1) {
            return (unsigned)melhor_ganhadora;
        }
        return idx_min;
    }

    /* Bot começando a vaza */
    if (e_count == 1) {
        return idx_max;
    }

    if (vaza_atual == 0 && limit == 3) {
        unsigned idx_mid = indices_ordenados[1];
        int val_mid = bot_values[idx_mid];
        int val_max = bot_values[idx_max];

        /* Mão com duas cartas fortes: geralmente sai com a do meio e guarda a maior */
        if (val_mid >= 9 && val_max >= 11) {
            if (estilo == BOT_STYLE_TRICKSTER && randf_unit() < 0.25f) {
                return idx_min;
            }
            return idx_mid;
        }

        /* Uma manilha e resto fraco: alterna entre garantir a 1ª ou chamar o blefe com a menor */
        if (val_max >= 11 && val_mid <= 7) {
            if (randf_unit() < 0.55f) {
                return idx_max;
            }
            return idx_min;
        }

        /* Mão média/fraca */
        float r = randf_unit();
        if (r < 0.40f) {
            return idx_max;
        }
        if (r < 0.65f) {
            return idx_mid;
        }
        return idx_min;
    }

    if (vaza_atual == 1 && limit == 2) {
        int val_min = bot_values[idx_min];
        int val_max_2 = bot_values[idx_max];

        if (l_count == 1) {
            if (val_max_2 >= 12 && val_min <= 7 &&
                (estilo == BOT_STYLE_TRICKSTER || randf_unit() < 0.30f)) {
                return idx_min;
            }
            return idx_max;
        }

        if (w_count == 1) {
            if (val_min >= 10 && val_max_2 >= 10) {
                return idx_min;
            }
            return idx_max;
        }
    }

    return idx_max;
}

float bot_ai_evaluate_hand(BotAI ai, const int *bot_values, unsigned bot_count,
                           const BotAIState *state) {
    int valores[MAX_HAND_CARDS];
    unsigned count = collect_bot_values(bot_values, bot_count, state, valores);
    if (count == 0) {
        return 0.0f;
    }

    unsigned cartas_na_vaza = (state != NULL) ? state->cards_on_table : 0;
    int jogador_comecou_vaza = (state != NULL) ? state->human_started_trick : 1;
    unsigned vaza_atual = (state != NULL) ? state->trick_index : 0;
    int valor_mesa = (state != NULL) ? state->table_card_value : 0;
    unsigned w_count = (state != NULL) ? state->human_tricks : 0;
    unsigned l_count = (state != NULL) ? state->bot_tricks : 0;
    unsigned e_count = (state != NULL) ? state->draw_tricks : 0;
    int primeiramao = (state != NULL) ? state->first_trick_winner : 0;
    int has_pending_ally = (state != NULL) ? state->has_pending_ally : 0;
    int bot_already_played = (state != NULL) ? state->bot_already_played : 0;

    int maior_bruto = max_value_in(valores, count);

    /* Checagem matemática imediata ou vitória garantida pelas cartas restantes */
    if (has_guaranteed_win(ai, bot_values, bot_count, state)) {
        return 0.98f;
    }

    if (cartas_na_vaza == 1 && !has_pending_ally &&
        (jogador_comecou_vaza || (bot_already_played && valor_mesa > 0))) {
        int best_for_trick = bot_already_played
                                 ? state->bot_table_card_value
                                 : maxi_local(maior_bruto, (state != NULL) ? state->bot_table_card_value : 0);
        int derrota_imediata =
            (w_count == 1 && l_count == 0 && best_for_trick <= valor_mesa) ||
            (e_count == 1 && best_for_trick < valor_mesa) ||
            (vaza_atual == 2 &&
             (best_for_trick < valor_mesa ||
              (best_for_trick == valor_mesa && primeiramao == 1)));
        if (derrota_imediata) {
            return 0.02f;
        }
    }

    /* Considera manilhas altas já vistas na mesa */
    int vistas[MAX_SEEN_CARDS * 2];
    unsigned v_count = 0;
    if (ai != NULL) {
        for (unsigned i = 0; i < ai->num_cartas_jogador_vistas; i++) {
            vistas[v_count++] = ai->cartas_jogador_vistas[i];
        }
        for (unsigned i = 0; i < ai->num_cartas_bot_vistas; i++) {
            vistas[v_count++] = ai->cartas_bot_vistas[i];
        }
    }

    int zap_saiu = array_has_int(vistas, v_count, 14);
    int copas_saiu = array_has_int(vistas, v_count, 13);
    int espadilha_saiu = array_has_int(vistas, v_count, 12);

    float valores_ajustados[MAX_HAND_CARDS];
    for (unsigned i = 0; i < count; i++) {
        int v = valores[i];
        float efetivo = (float)v;
        if (v == 13 && zap_saiu) {
            efetivo += 0.8f;
        } else if (v == 12 && zap_saiu && copas_saiu) {
            efetivo += 0.9f;
        } else if (v == 11 && zap_saiu && copas_saiu && espadilha_saiu) {
            efetivo += 1.0f;
        }
        valores_ajustados[i] = clampf_local(efetivo, 1.0f, 14.5f);
    }

    /* Ordena em ordem decrescente */
    for (unsigned i = 0; i < count; i++) {
        for (unsigned j = i + 1; j < count; j++) {
            if (valores_ajustados[j] > valores_ajustados[i]) {
                float tmp = valores_ajustados[i];
                valores_ajustados[i] = valores_ajustados[j];
                valores_ajustados[j] = tmp;
            }
        }
    }

    float forca_base = 0.0f;
    if (e_count == 1 || count == 1) {
        forca_base = clampf_local((valores_ajustados[0] - 1.0f) / 13.0f, 0.0f, 1.0f);
    } else if (count == 2) {
        float norm1 = clampf_local((valores_ajustados[0] - 1.0f) / 13.0f, 0.0f, 1.0f);
        float norm2 = clampf_local((valores_ajustados[1] - 1.0f) / 13.0f, 0.0f, 1.0f);
        forca_base = norm1 * 0.65f + norm2 * 0.35f;
    } else {
        float n1 = clampf_local((valores_ajustados[0] - 1.0f) / 13.0f, 0.0f, 1.0f);
        float n2 = clampf_local((valores_ajustados[1] - 1.0f) / 13.0f, 0.0f, 1.0f);
        float n3 = clampf_local((valores_ajustados[2] - 1.0f) / 13.0f, 0.0f, 1.0f);
        forca_base = n1 * 0.50f + n2 * 0.35f + n3 * 0.15f;
    }

    if (l_count == 1 && w_count == 0) {
        forca_base += 0.22f;
    } else if (w_count == 1 && l_count == 0) {
        forca_base -= 0.20f;
    }

    if (vaza_atual == 2) {
        if (primeiramao == 2) {
            forca_base += 0.08f;
        } else if (primeiramao == 1) {
            forca_base -= 0.08f;
        }
    }

    if (ai != NULL &&
        (ai->poder_jogador_usado == 1 ||
         ai->poder_jogador_usado == 3 ||
         ai->poder_jogador_usado == 4)) {
        forca_base -= 0.05f;
    }

    return clampf_local(forca_base, 0.0f, 1.0f);
}

float bot_ai_bluff_suspicion(BotAI ai, const BotAIState *state) {
    float suspeita = (ai != NULL) ? ai->suspeita_blefe_base : 0.0f;
    unsigned l_count = (state != NULL) ? state->bot_tricks : 0;
    unsigned pponto = (state != NULL) ? state->human_score : 0;
    unsigned bponto = (state != NULL) ? state->bot_score : 0;

    if (ai != NULL && l_count == 1 && ai->num_cartas_jogador_vistas > 0) {
        int ultima_jogador = ai->cartas_jogador_vistas[ai->num_cartas_jogador_vistas - 1];
        if (ultima_jogador <= 6) {
            suspeita += 0.16f;
        }
    }

    if (bponto >= 9 && pponto <= 6) {
        suspeita += 0.10f;
    }

    int jogador_mostrou_manilha = 0;
    if (ai != NULL) {
        for (unsigned i = 0; i < ai->num_cartas_jogador_vistas; i++) {
            if (ai->cartas_jogador_vistas[i] >= 11) {
                jogador_mostrou_manilha = 1;
                break;
            }
        }
    }

    if (jogador_mostrou_manilha || (ai != NULL && ai->poder_jogador_usado == 1)) {
        suspeita -= 0.12f;
    }

    suspeita += randf_range_local(-0.08f, 0.08f);
    return clampf_local(suspeita, -0.25f, 0.55f);
}

int bot_ai_decide_request_truco(BotAI ai, const int *bot_values, unsigned bot_count,
                                const BotAIState *state) {
    if (bot_values == NULL || bot_count == 0 || state == NULL) {
        return 0;
    }

    unsigned truco = state->truco_level;
    int ultimo_a_trucar = state->last_truco_caller;
    unsigned pponto = state->human_score;
    unsigned bponto = state->bot_score;
    unsigned cartas_na_vaza = state->cards_on_table;
    int jogador_comecou_vaza = state->human_started_trick;
    int valor_mesa = state->table_card_value;
    unsigned vaza_atual = state->trick_index;
    unsigned l_count = state->bot_tricks;
    BotHandStyle estilo = (ai != NULL) ? ai->estilo_mao : BOT_STYLE_BALANCED;

    if (truco >= 4 || ultimo_a_trucar == 2 || pponto >= 11 || bponto >= 11) {
        return 0;
    }

    int proximo_nivel = (int)truco + 1;
    int blefe_ultimo_turno_carta_fraca =
        (vaza_atual == 2 && cartas_na_vaza == 1 && jogador_comecou_vaza &&
         valor_mesa > 0 && valor_mesa <= 7);

    float forca = bot_ai_evaluate_hand(ai, bot_values, bot_count, state);
    if (forca <= 0.05f) {
        if (blefe_ultimo_turno_carta_fraca && proximo_nivel <= 2) {
            float chance_blefe_final = 0.20f;
            if (estilo == BOT_STYLE_CAUTIOUS) {
                chance_blefe_final = 0.10f;
            } else if (estilo == BOT_STYLE_AGGRESSIVE) {
                chance_blefe_final = 0.28f;
            } else if (estilo == BOT_STYLE_TRICKSTER) {
                chance_blefe_final = 0.34f;
            }

            if (valor_mesa <= 5) {
                chance_blefe_final += 0.06f;
            }
            if (proximo_nivel == 2) {
                chance_blefe_final -= 0.10f;
            }
            if (randf_unit() < maxf_local(chance_blefe_final, 0.0f)) {
                if (ai != NULL) {
                    ai->bot_blefando_nesta_mao = 1;
                }
                return 1;
            }
        }

        if (truco == 0 && vaza_atual == 2 &&
            (estilo == BOT_STYLE_TRICKSTER || estilo == BOT_STYLE_AGGRESSIVE)) {
            if (randf_unit() < 0.10f) {
                if (ai != NULL) {
                    ai->bot_blefando_nesta_mao = 1;
                }
                return 1;
            }
        }
        return 0;
    }

    int valores[MAX_HAND_CARDS];
    unsigned v_count = collect_bot_values(bot_values, bot_count, state, valores);
    int maior_bruto = max_value_in(valores, v_count);

    if (has_guaranteed_win(ai, bot_values, bot_count, state)) {
        if (vaza_atual == 0 && !is_immediate_win(maior_bruto, state)) {
            return randf_unit() < 0.85f;
        }
        return 1;
    }

    if (forca >= 0.95f) {
        return randf_unit() < ((vaza_atual == 0) ? 0.85f : 0.92f);
    }

    static const float limiares[4] = {0.66f, 0.76f, 0.85f, 0.91f};
    float limiar = limiares[clampi_local(proximo_nivel - 1, 0, 3)];

    if (estilo == BOT_STYLE_AGGRESSIVE) {
        limiar -= 0.05f;
    } else if (estilo == BOT_STYLE_CAUTIOUS) {
        limiar += 0.06f;
    } else if (estilo == BOT_STYLE_TRICKSTER) {
        limiar -= 0.02f;
    }

    if (forca >= limiar) {
        float margem = clampf_local((forca - limiar) / 0.25f, 0.0f, 1.0f);
        float base_chance = (proximo_nivel == 1) ? 0.62f : 0.68f;
        float chance_valor = clampf_local(base_chance + margem * 0.28f, 0.62f, 0.94f);
        if (forca >= 0.72f && maior_bruto >= 14 && vaza_atual == 0 && proximo_nivel == 1) {
            chance_valor = maxf_local(chance_valor, 0.82f);
        }
        if (randf_unit() < chance_valor) {
            return 1;
        }
    }

    /* Blefe ocasional */
    if (forca < 0.48f && proximo_nivel <= 2) {
        float chance_blefe = 0.13f;
        if (estilo == BOT_STYLE_CAUTIOUS) {
            chance_blefe = 0.06f;
        } else if (estilo == BOT_STYLE_AGGRESSIVE) {
            chance_blefe = 0.20f;
        } else if (estilo == BOT_STYLE_TRICKSTER) {
            chance_blefe = 0.24f;
        }

        if (l_count == 1 || (ai != NULL && ai->bot_blefando_nesta_mao)) {
            chance_blefe += 0.08f;
        }
        if (blefe_ultimo_turno_carta_fraca) {
            chance_blefe += 0.10f;
        }
        if (proximo_nivel == 2) {
            chance_blefe -= 0.08f;
        }

        if (randf_unit() < maxf_local(chance_blefe, 0.0f)) {
            if (ai != NULL) {
                ai->bot_blefando_nesta_mao = 1;
            }
            return 1;
        }
    }

    return 0;
}

TrucoDecision bot_ai_decide_truco_response(BotAI ai, const int *bot_values, unsigned bot_count,
                                           const BotAIState *state, int next_level) {
    if (state == NULL || (bot_count == 0 && state->bot_table_card_value <= 0)) {
        return TRUCO_FOLD;
    }

    unsigned pponto = state->human_score;
    unsigned ponto = state->current_stake;
    int perderia_se_correr = (pponto + ponto) >= 12;
    BotHandStyle estilo = (ai != NULL) ? ai->estilo_mao : BOT_STYLE_BALANCED;

    float forca = bot_ai_evaluate_hand(ai, bot_values, bot_count, state);
    float suspeita = bot_ai_bluff_suspicion(ai, state);

    if (forca <= 0.05f && !perderia_se_correr) {
        if (next_level == 1 && estilo == BOT_STYLE_TRICKSTER && randf_unit() < 0.06f) {
            if (ai != NULL) {
                ai->bot_blefando_nesta_mao = 1;
            }
            return TRUCO_RAISE;
        }
        return TRUCO_FOLD;
    }

    float forca_efetiva = forca + suspeita * 0.45f + randf_range_local(-0.07f, 0.07f);
    if (estilo == BOT_STYLE_AGGRESSIVE) {
        forca_efetiva += 0.05f;
    } else if (estilo == BOT_STYLE_CAUTIOUS) {
        forca_efetiva -= 0.05f;
    }

    static const float limiares_aceitar[4] = {0.42f, 0.55f, 0.67f, 0.77f};
    static const float limiares_aumentar[4] = {0.73f, 0.83f, 0.90f, 2.0f};
    int idx_lvl = clampi_local(next_level - 1, 0, 3);

    if (has_guaranteed_win(ai, bot_values, bot_count, state)) {
        return (next_level < 4) ? TRUCO_RAISE : TRUCO_ACCEPT;
    }

    if (next_level < 4) {
        if (forca_efetiva >= limiares_aumentar[idx_lvl] && randf_unit() < 0.65f) {
            return TRUCO_RAISE;
        }

        if (suspeita >= 0.20f && next_level <= 2) {
            float chance_contra_blefe = (estilo == BOT_STYLE_CAUTIOUS) ? 0.04f : 0.12f;
            if (randf_unit() < chance_contra_blefe) {
                if (ai != NULL) {
                    ai->bot_blefando_nesta_mao = 1;
                }
                return TRUCO_RAISE;
            }
        }
    }

    if (forca_efetiva >= limiares_aceitar[idx_lvl] || perderia_se_correr) {
        return TRUCO_ACCEPT;
    }

    return TRUCO_FOLD;
}

int bot_ai_decide_mao_de_11(BotAI ai, const int *bot_values, unsigned bot_count,
                            const BotAIState *state) {
    if (bot_values == NULL || bot_count == 0) {
        return 0;
    }

    float forca = bot_ai_evaluate_hand(ai, bot_values, bot_count, state);
    unsigned pponto = (state != NULL) ? state->human_score : 0;
    BotHandStyle estilo = (ai != NULL) ? ai->estilo_mao : BOT_STYLE_BALANCED;
    float limiar = 0.48f;

    if (estilo == BOT_STYLE_AGGRESSIVE) {
        limiar -= 0.06f;
    } else if (estilo == BOT_STYLE_CAUTIOUS) {
        limiar += 0.07f;
    } else if (estilo == BOT_STYLE_TRICKSTER) {
        limiar -= 0.02f;
    }

    if (pponto >= 9) {
        limiar += 0.05f;
    } else if (pponto <= 6) {
        limiar -= 0.04f;
    }

    float forca_efetiva = forca + randf_range_local(-0.04f, 0.04f);
    return forca_efetiva >= limiar;
}
