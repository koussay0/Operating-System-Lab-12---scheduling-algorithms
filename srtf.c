#include <stdlib.h>
#include <math.h>
#include "sched.h"
#define SRTF_EPS 1e-9
typedef struct { Queue ready; } SrtfState;
static void reset(Scheduler*s){q_clear(&((SrtfState*)s->state)->ready);} static void add(Scheduler*s,Process*p,double now){(void)now;q_push(&((SrtfState*)s->state)->ready,p);} static void requeue(Scheduler*s,Process*p,LeftReason why,double now){(void)why;(void)now;q_push(&((SrtfState*)s->state)->ready,p);}
static Process*pick(Scheduler*s,double now){(void)now;Queue*q=&((SrtfState*)s->state)->ready;if(q_empty(q))return NULL;size_t best=0;for(size_t i=1;i<q->len;i++){Process*a=q->items[i],*b=q->items[best];if(a->remaining<b->remaining-SRTF_EPS||(fabs(a->remaining-b->remaining)<=SRTF_EPS&&(a->arrival<b->arrival-SRTF_EPS||(fabs(a->arrival-b->arrival)<=SRTF_EPS&&a->pid<b->pid))))best=i;}return q_remove_at(q,best);}
static int preempts(Scheduler*s,const Process*running,const Process*arrived){(void)s;return arrived->remaining<running->remaining-SRTF_EPS;} static void destroy(Scheduler*s){q_free(&((SrtfState*)s->state)->ready);}
Scheduler*srtf_new(void){Scheduler*s=calloc(1,sizeof*s);SrtfState*st=calloc(1,sizeof*st);if(!s||!st){free(s);free(st);return NULL;}q_init(&st->ready);s->name="SRTF";s->state=st;s->reset=reset;s->add=add;s->requeue=requeue;s->pick=pick;s->preempts=preempts;s->destroy=destroy;return s;}
