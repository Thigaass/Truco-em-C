#ifndef STACK_H
#define STACK_H

// TAD - pilha - vetor dinâmico

typedef struct stack_ *Stack;
Stack stack_create(unsigned capacidade);
void stack_destroy(Stack s);
int stack_push(Stack s, int element);
int stack_pop(Stack s, int *element);
int stack_top(Stack s, int *element);
int stack_empty(Stack s);
unsigned stack_size(Stack s);

#endif