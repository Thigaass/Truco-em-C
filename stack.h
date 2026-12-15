/**
 * @file stack.h
 * @brief TAD pilha genérica com vetor dinâmico.
 */
#ifndef STACK_H
#define STACK_H

/** Tipo opaco da pilha. */
typedef struct stack *Stack;

/**
 * @brief Cria uma pilha vazia.
 * @return A nova pilha, ou NULL se faltar memória.
 */
Stack stack_create(void);

/**
 * @brief Libera a pilha, mas não os elementos guardados nela.
 * @param s Pilha (NULL é ignorado).
 */
void stack_destroy(Stack s);

/**
 * @brief Insere um elemento no topo.
 * @param s Pilha.
 * @param element Ponteiro a guardar.
 * @return 1 em caso de sucesso, 0 em caso de falha.
 */
int stack_push(Stack s, void *element);

/**
 * @brief Remove o elemento do topo.
 * @param s Pilha.
 * @param element Recebe o elemento removido.
 * @return 1 em caso de sucesso, 0 se a operação for inválida.
 */
int stack_pop(Stack s, void **element);

/**
 * @brief Consulta o topo sem removê-lo.
 * @param s Pilha.
 * @param element Recebe o elemento do topo.
 * @return 1 em caso de sucesso, 0 se a operação for inválida.
 */
int stack_top(Stack s, void **element);

/**
 * @brief Verifica se a pilha está vazia.
 * @param s Pilha.
 * @return 1 se estiver vazia ou for NULL, 0 caso contrário.
 */
int stack_is_empty(Stack s);

/**
 * @brief Retorna a quantidade de elementos atualmente na pilha.
 * @param s Pilha.
 * @return Número de elementos, ou 0 se s for NULL.
 */
unsigned stack_size(Stack s);

#endif
