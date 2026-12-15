#include "stack.h"
#include <stdlib.h>

struct stack_{
    unsigned size;
    unsigned capacity;
    int *v;
            };
static int stack_resize(Stack s, unsigned new_capacity){
    int *new_ = malloc(new_capacity * sizeof *new_);
    if(new_ == NULL) return 0;
    for(unsigned i = 0; i < s->size; i++){
        new_[i] = s->v[i];
    }
    free(s->v);
    s->v = new_;
    s->capacity = new_capacity;
    return 1;
}
Stack stack_create(unsigned capacidade){
    if(capacidade == 0) return NULL;

    Stack s = malloc(sizeof *s);
    if(s == NULL) return NULL;

    s->v = malloc(capacidade * sizeof *s->v);
    
    if(s->v == NULL){
        free(s);
        return NULL;
    }

    s->capacity = capacidade;
    s->size = 0;
    return s;
}
void stack_destroy(Stack s){
    if(s != NULL){
        free(s->v);
        free(s);
    }
}
int stack_push(Stack s, int element){
    if(s == NULL) return 0;

    if(s->size == s->capacity)
        if(!stack_resize(s, 2 * s->capacity)) return 0;
    
    s->v[s->size] = element;
    s->size++;
    return 1;
}
int stack_pop(Stack s, int *element){
    if(!stack_top(s, element)) return  0;
    
    s->size--;

    if(s->capacity > 2 && s->size <= s->capacity / 4){
        unsigned new_ = s->capacity / 2;
        if(new_ < 2) new_ = 2;
        stack_resize(s, new_);
    }
    return 1;
}
int stack_top(Stack s, int *element){
    if(s == NULL || element == NULL || stack_empty(s))
        return 0;

    *element = s->v[s->size - 1];
    return 1;
}
int stack_empty(Stack s){
    return s == NULL || s->size == 0;
}
unsigned stack_size(Stack s){
    if(s == NULL) return 0;
    else return s->size;
}