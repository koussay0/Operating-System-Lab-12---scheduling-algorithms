#include <stdlib.h>
#include <string.h>

#include "sched.h"

void q_init(Queue *q)
{
    q->items = NULL;
    q->len = 0;
    q->cap = 0;
}

void q_free(Queue *q)
{
    free(q->items);
    q_init(q);
}

void q_clear(Queue *q)
{
    q->len = 0;
}

void q_push(Queue *q, Process *p)
{
    if (q->len == q->cap) {
        size_t cap = q->cap ? q->cap * 2 : 16;
        Process **items = realloc(q->items, cap * sizeof *items);
        if (!items)
            abort();
        q->items = items;
        q->cap = cap;
    }
    q->items[q->len++] = p;
}

Process *q_remove_at(Queue *q, size_t i)
{
    if (i >= q->len)
        return NULL;
    Process *p = q->items[i];
    memmove(&q->items[i], &q->items[i + 1], (q->len - i - 1) * sizeof *q->items);
    q->len--;
    return p;
}

Process *q_pop_front(Queue *q)
{
    return q_remove_at(q, 0);
}

int q_empty(const Queue *q)
{
    return q->len == 0;
}
