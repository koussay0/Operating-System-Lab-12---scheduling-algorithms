#include <stdlib.h>

#include "sched.h"

static void fcfs_reset(Scheduler *s)
{
    q_clear(s->state);
}

static void fcfs_add(Scheduler *s, Process *p, double now)
{
    (void)now;
    q_push(s->state, p);
}

static void fcfs_requeue(Scheduler *s, Process *p, LeftReason why, double now)
{
    (void)why;
    (void)now;
    q_push(s->state, p);
}

static Process *fcfs_pick(Scheduler *s, double now)
{
    (void)now;
    return q_pop_front(s->state);
}

static void fcfs_destroy(Scheduler *s)
{
    q_free(s->state);
}

Scheduler *fcfs_new(void)
{
    Scheduler *s = calloc(1, sizeof *s);
    Queue *q = malloc(sizeof *q);
    if (!s || !q)
        abort();
    q_init(q);
    s->name = "FCFS";
    s->state = q;
    s->destroy = fcfs_destroy;
    s->reset = fcfs_reset;
    s->add = fcfs_add;
    s->requeue = fcfs_requeue;
    s->pick = fcfs_pick;
    return s;
}

void scheduler_free(Scheduler *s)
{
    if (!s)
        return;
    if (s->destroy)
        s->destroy(s);
    free(s->state);
    free(s);
}
