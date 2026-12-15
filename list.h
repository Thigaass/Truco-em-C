/**
 * @file list.h
 * @brief TAD lista duplamente encadeada circular com sentinela e iterador
 */
#ifndef LIST_H
#define LIST_H

/** Tipo opaco da lista. */
typedef struct list *List;

/** Tipo opaco do iterador da lista. */
typedef struct list_iter *ListIter;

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

/**
 * @brief Remove e retorna o primeiro elemento da lista.
 * @param l Lista.
 * @param element Recebe o elemento removido (se não for NULL).
 * @return 1 em caso de sucesso, 0 se a lista for NULL ou estiver vazia.
 */
int list_remove_begin(List l, void **element);

/**
 * @brief Remove e retorna o último elemento da lista.
 * @param l Lista.
 * @param element Recebe o elemento removido (se não for NULL).
 * @return 1 em caso de sucesso, 0 se a lista for NULL ou estiver vazia.
 */
int list_remove_end(List l, void **element);

/**
 * @brief Consulta o primeiro elemento sem removê-lo.
 * @param l Lista.
 * @param element Recebe o primeiro elemento.
 * @return 1 em caso de sucesso, 0 se a lista for NULL/vazia ou element for NULL.
 */
int list_front(List l, void **element);

/**
 * @brief Consulta o último elemento sem removê-lo.
 * @param l Lista.
 * @param element Recebe o último elemento.
 * @return 1 em caso de sucesso, 0 se a lista for NULL/vazia ou element for NULL.
 */
int list_back(List l, void **element);

/**
 * @brief Verifica se a lista está vazia.
 * @param l Lista.
 * @return 1 se estiver vazia ou for NULL, 0 caso contrário.
 */
int list_is_empty(List l);

/**
 * @brief Retorna a quantidade de elementos atualmente na lista.
 * @param l Lista.
 * @return Número de elementos, ou 0 se l for NULL.
 */
unsigned list_size(List l);

/**
 * @brief Cria um iterador posicionado no primeiro elemento da lista.
 * @param l Lista.
 * @return Novo iterador (inválido se a lista estiver vazia), ou NULL se l for NULL ou faltar memória.
 */
ListIter list_iter_begin(List l);

/**
 * @brief Cria um iterador posicionado no último elemento da lista.
 * @param l Lista.
 * @return Novo iterador (inválido se a lista estiver vazia), ou NULL se l for NULL ou faltar memória.
 */
ListIter list_iter_end(List l);

/**
 * @brief Libera o iterador.
 * @param it Iterador (NULL é ignorado).
 */
void list_iter_destroy(ListIter it);

/**
 * @brief Verifica se o iterador aponta para um elemento válido da lista.
 * @param it Iterador.
 * @return 1 se válido, 0 caso contrário ou se it for NULL.
 */
int list_iter_is_valid(ListIter it);

/**
 * @brief Avança o iterador para o próximo elemento.
 * @param it Iterador.
 * @return 1 se o iterador continuar em um elemento válido, 0 caso contrário.
 */
int list_iter_next(ListIter it);

/**
 * @brief Recua o iterador para o elemento anterior.
 * @param it Iterador.
 * @return 1 se o iterador continuar em um elemento válido, 0 caso contrário.
 */
int list_iter_prev(ListIter it);

/**
 * @brief Lê o elemento na posição atual do iterador sem removê-lo.
 * @param it Iterador.
 * @param element Recebe o elemento atual.
 * @return 1 em caso de sucesso, 0 se o iterador for inválido ou element for NULL.
 */
int list_iter_get(ListIter it, void **element);

/**
 * @brief Insere um novo elemento imediatamente antes da posição atual do iterador.
 * @param it Iterador.
 * @param element Ponteiro a guardar.
 * @return 1 em caso de sucesso, 0 em caso de falha ou iterador inválido.
 */
int list_iter_insert_before(ListIter it, void *element);

/**
 * @brief Insere um novo elemento imediatamente após a posição atual do iterador.
 * @param it Iterador.
 * @param element Ponteiro a guardar.
 * @return 1 em caso de sucesso, 0 em caso de falha ou iterador inválido.
 */
int list_iter_insert_after(ListIter it, void *element);

/**
 * @brief Remove o elemento atual do iterador e avança para o próximo elemento.
 * @param it Iterador (fica inválido se o elemento removido era o último).
 * @param element Recebe o elemento removido (se não for NULL).
 * @return 1 em caso de sucesso, 0 se o iterador for inválido.
 */
int list_iter_remove(ListIter it, void **element);

#endif
