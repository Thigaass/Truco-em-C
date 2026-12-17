#include <stdlib.h>
#include "list.h"

typedef struct node
{
    void *value;
    struct node *back;
    struct node *next;
} Node;

struct list
{
    Node *sentinel;
    unsigned size;
};

struct list_iter
{
    List list;
    Node *current;
};

/* Insere um novo nó imediatamente antes de 'target'. */
static int insert_before_node(List l, Node *target, void *element)
{
    Node *n = malloc(sizeof *n);
    if (n == NULL)
        return 0;

    n->value = element;
    n->next = target;
    n->back = target->back;
    target->back->next = n;
    target->back = n;

    l->size++;
    return 1;
}

/* Remove 'target' da lista (nunca deve ser chamada com o sentinela). */
static void remove_node(List l, Node *target, void **element)
{
    if (element != NULL)
    {
        *element = target->value;
    }

    target->back->next = target->next;
    target->next->back = target->back;
    free(target);

    l->size--;
}

List list_create(void)
{
    List l = malloc(sizeof *l);
    if (l == NULL)
        return NULL;

    l->sentinel = malloc(sizeof *l->sentinel);
    if (l->sentinel == NULL)
    {
        free(l);
        return NULL;
    }

    l->sentinel->value = NULL;
    l->sentinel->next = l->sentinel;
    l->sentinel->back = l->sentinel;
    l->size = 0;

    return l;
}

void list_destroy(List l)
{
    if (l == NULL)
        return;

    Node *p = l->sentinel->next;
    while (p != l->sentinel)
    {
        Node *prox = p->next;
        free(p);
        p = prox;
    }

    free(l->sentinel);
    free(l);
}

int list_insert_begin(List l, void *element)
{
    if (l == NULL)
        return 0;
    return insert_before_node(l, l->sentinel->next, element);
}

int list_insert_end(List l, void *element)
{
    if (l == NULL)
        return 0;
    return insert_before_node(l, l->sentinel, element);
}

int list_remove_begin(List l, void **element)
{
    if (list_is_empty(l))
        return 0;
    remove_node(l, l->sentinel->next, element);
    return 1;
}

int list_remove_end(List l, void **element)
{
    if (list_is_empty(l))
        return 0;
    remove_node(l, l->sentinel->back, element);
    return 1;
}

int list_front(List l, void **element)
{
    if (element == NULL || list_is_empty(l))
        return 0;
    *element = l->sentinel->next->value;
    return 1;
}

int list_back(List l, void **element)
{
    if (element == NULL || list_is_empty(l))
        return 0;
    *element = l->sentinel->back->value;
    return 1;
}

int list_is_empty(List l)
{
    return l == NULL || l->size == 0;
}

unsigned list_size(List l)
{
    if (l == NULL)
        return 0;
    return l->size;
}

ListIter list_iter_begin(List l)
{
    if (l == NULL)
        return NULL;

    ListIter it = malloc(sizeof *it);
    if (it == NULL)
        return NULL;

    it->list = l;
    it->current = l->sentinel->next;
    return it;
}

ListIter list_iter_end(List l)
{
    if (l == NULL)
        return NULL;

    ListIter it = malloc(sizeof *it);
    if (it == NULL)
        return NULL;

    it->list = l;
    it->current = l->sentinel->back;
    return it;
}

void list_iter_destroy(ListIter it)
{
    free(it);
}

int list_iter_is_valid(ListIter it)
{
    return it != NULL && it->list != NULL && it->current != it->list->sentinel;
}

int list_iter_next(ListIter it)
{
    if (!list_iter_is_valid(it))
        return 0;
    it->current = it->current->next;
    return list_iter_is_valid(it);
}

int list_iter_prev(ListIter it)
{
    if (!list_iter_is_valid(it))
        return 0;
    it->current = it->current->back;
    return list_iter_is_valid(it);
}

int list_iter_get(ListIter it, void **element)
{
    if (element == NULL || !list_iter_is_valid(it))
        return 0;
    *element = it->current->value;
    return 1;
}

int list_iter_insert_before(ListIter it, void *element)
{
    if (!list_iter_is_valid(it))
        return 0;
    return insert_before_node(it->list, it->current, element);
}

int list_iter_insert_after(ListIter it, void *element)
{
    if (!list_iter_is_valid(it))
        return 0;
    return insert_before_node(it->list, it->current->next, element);
}

int list_iter_remove(ListIter it, void **element)
{
    if (!list_iter_is_valid(it))
        return 0;

    Node *to_remove = it->current;
    it->current = to_remove->next;
    remove_node(it->list, to_remove, element);
    return 1;
}
