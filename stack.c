#include <stdlib.h>
#include "stack.h"

#define MIN_CAPACITY 8

struct stack {
    unsigned size;
    unsigned capacity;
    void **items;
};

static int resize(Stack s, unsigned new_capacity) {
    void **new_items = realloc(s->items, new_capacity * sizeof *new_items);
    if (new_items == NULL) return 0;

    s->items = new_items;
    s->capacity = new_capacity;
    return 1;
}

Stack stack_create(void) {
    Stack s = malloc(sizeof *s);
    if (s == NULL) return NULL;

    s->items = malloc(MIN_CAPACITY * sizeof *s->items);
    if (s->items == NULL) {
        free(s);
        return NULL;
    }

    s->size = 0;
    s->capacity = MIN_CAPACITY;
    return s;
}

void stack_destroy(Stack s) {
    if (s == NULL) return;
    free(s->items);
    free(s);
}

int stack_push(Stack s, void *element) {
    if (s == NULL) return 0;

    if (s->size == s->capacity && !resize(s, 2 * s->capacity))
        return 0;

    s->items[s->size++] = element;
    return 1;
}

int stack_pop(Stack s, void **element) {
    if (!stack_top(s, element)) return 0;

    s->size--;

    if (s->capacity > MIN_CAPACITY && s->size <= s->capacity / 4)
        resize(s, s->capacity / 2);

    return 1;
}

int stack_top(Stack s, void **element) {
    if (element == NULL || stack_is_empty(s)) return 0;

    *element = s->items[s->size - 1];
    return 1;
}

int stack_is_empty(Stack s) {
    return s == NULL || s->size == 0;
}

unsigned stack_size(Stack s)
{
    if (s == NULL)
        return 0;
    return s->size;
}
