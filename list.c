#include <stdlib.h>
#include "list.h"

typedef struct node {
    void* value;
    struct node *back;
    struct node *next;
}Node;

struct list{
    Node *sentinel;
    unsigned size;
};

List list_create(void){
    List l = malloc(sizeof *l);
    if(l == NULL) return NULL;

    l->sentinel = malloc(sizeof *l->sentinel);
    if(l->sentinel == NULL){
        free(l);
        return NULL;
    }
    
    l->sentinel->value = NULL;
    l->sentinel->next = l->sentinel;
    l->sentinel->back = l->sentinel;
    l->size = 0;

    return l;
}

void list_destroy(List l){
    if(l == NULL) return;

    Node *p = l->sentinel->next;
    while(p != l->sentinel){
        Node *prox = p->next;
        free(p);
        p = prox;
    }
    free(l->sentinel);
    free(l);
}

int list_insert_begin(List l, void* element){
    if(l == NULL) return 0;

    Node *n = malloc(sizeof *n);
    if(n == NULL) return 0;

    n->value = element;
    
    n->next = l->sentinel->next;
    n->back = l->sentinel;
    l->sentinel->next = n;
    n->next->back = n;

    l->size++;

    return 1;
}

int list_insert_end(List l, void* element){
    if(l == NULL) return 0;

    Node *n = malloc(sizeof *n);
    if(n == NULL) return 0;

    n->value = element;
    
    n->next = l->sentinel;
    n->back = l->sentinel->back;
    n->back->next = n;
    n->next->back = n;

    l->size++;

    return 1;
}