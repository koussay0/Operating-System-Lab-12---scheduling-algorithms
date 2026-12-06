#include <stdlib.h>
#include "sched.h"
typedef struct { Queue ready; double quantum; } RrState;
static void reset(Scheduler*s){q_clear(&((RrState*)s->state)->ready);} static void add(Scheduler*s,Process*p,double now){(void)now;q_push(&((RrState*)s->state)->ready,p);}
static void requeue(Scheduler*s,Process*p,LeftReason why,double now){(void)why;(void)now;q_push(&((RrState*)s->state)->ready,p);} static Process*pick(Scheduler*s,double now){(void)now;return q_pop_front(&((RrState*)s->state)->ready);}
static double slice(Scheduler*s,const Process*p){(void)p;return ((RrState*)s->state)->quantum;} static void destroy(Scheduler*s){q_free(&((RrState*)s->state)->ready);}
Scheduler*rr_new(double quantum_ms){if(!(quantum_ms>0))return NULL;Scheduler*s=calloc(1,sizeof*s);RrState*st=calloc(1,sizeof*st);if(!s||!st){free(s);free(st);return NULL;}q_init(&st->ready);st->quantum=quantum_ms;s->name="RR";s->state=st;s->reset=reset;s->add=add;s->requeue=requeue;s->pick=pick;s->slice=slice;s->destroy=destroy;return s;}
