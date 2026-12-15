/**
 * @file list.h
 * @brief TAD lista duplamente encadeada circular com sentinela e iterador
 */
#ifndef LIST_H
#define LIST_H

/** Tipo opaco da lista. */
typedef struct list *List;

/**
 * @brief Cria uma lista vazia, inicializando o sentinela.
 * @return A nova lista, ou NULL se malloc falhar.
 */
List list_create(void);

/**
 * @brief Libera a lista, mas não os elementos guardados nela.
 * @param l Lista (NULL é ignorado).
 */
void list_destroy(List l);

/**
 * @brief Insere um novo elemento no inicio da lista.
 * @param l Lista.
 * @param element Ponteiro a guardar.
 * @return 1 em caso de sucesso, 0 em caso de falha.
 */
int list_insert_begin(List l, void* element);

/**
 * @brief Insere um novo elemento no fim da lista.
 * @param l Lista.
 * @param element Ponteiro a guardar.
 * @return 1 em caso de sucesso, 0 em caso de falha.
 */
int list_insert_end(List l, void* element);


#endif
