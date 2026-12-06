#include <stdlib.h>
#include <math.h>
#include "sched.h"
#define MLFQ_EPS 1e-9
/* The picker is deliberately a function pointer per level, as required by the lab. */
typedef Process *(*LevelPickFn)(Queue *q, double now);
typedef struct { Queue ready; double quantum; LevelPickFn pick_fn; } MlfqLevel;
typedef struct { size_t count; MlfqLevel *levels; } MlfqState;
static Process *pick_fifo(Queue*q,double now){(void)now;return q_pop_front(q);}
static Process *pick_shortest(Queue*q,double now){(void)now;if(q_empty(q))return NULL;size_t best=0;for(size_t i=1;i<q->len;i++){Process*a=q->items[i],*b=q->items[best];if(a->remaining<b->remaining-MLFQ_EPS||(fabs(a->remaining-b->remaining)<=MLFQ_EPS&&(a->arrival<b->arrival-MLFQ_EPS||(fabs(a->arrival-b->arrival)<=MLFQ_EPS&&a->pid<b->pid))))best=i;}return q_remove_at(q,best);}
static void reset(Scheduler*s){MlfqState*st=s->state;for(size_t i=0;i<st->count;i++)q_clear(&st->levels[i].ready);}
static void add(Scheduler*s,Process*p,double now){(void)now;MlfqState*st=s->state;p->level=0;q_push(&st->levels[0].ready,p);}
static void requeue(Scheduler*s,Process*p,LeftReason why,double now){(void)now;MlfqState*st=s->state;size_t lvl=(size_t)p->level;if(lvl>=st->count)lvl=st->count-1;if(why==LEFT_SLICE_END&&lvl+1<st->count)lvl++;p->level=(int)lvl;q_push(&st->levels[lvl].ready,p);}
static Process*pick(Scheduler*s,double now){MlfqState*st=s->state;for(size_t i=0;i<st->count;i++)if(!q_empty(&st->levels[i].ready))return st->levels[i].pick_fn(&st->levels[i].ready,now);return NULL;}
static double slice(Scheduler*s,const Process*p){MlfqState*st=s->state;size_t lvl=(size_t)p->level;if(lvl>=st->count)lvl=st->count-1;return st->levels[lvl].quantum;}
static int preempts(Scheduler*s,const Process*running,const Process*arrived){(void)s;/* New arrivals enter level zero; only higher-priority arrivals preempt. */return arrived->level<running->level;}
static void destroy(Scheduler*s){MlfqState*st=s->state;if(!st)return;for(size_t i=0;i<st->count;i++)q_free(&st->levels[i].ready);free(st->levels);free(st);s->state=NULL;}
Scheduler*mlfq_new(size_t levels,const double*quantums,const MlfqPolicy*policies){if(levels==0||!quantums||!policies)return NULL;Scheduler*s=calloc(1,sizeof*s);MlfqState*st=calloc(1,sizeof*st);if(!s||!st){free(s);free(st);return NULL;}st->levels=calloc(levels,sizeof*st->levels);if(!st->levels){free(st);free(s);return NULL;}st->count=levels;for(size_t i=0;i<levels;i++){if(!(quantums[i]>0)|| (policies[i]!=MLFQ_FIFO&&policies[i]!=MLFQ_SHORTEST_REMAINING)){for(size_t j=0;j<i;j++)q_free(&st->levels[j].ready);free(st->levels);free(st);free(s);return NULL;}q_init(&st->levels[i].ready);st->levels[i].quantum=quantums[i];st->levels[i].pick_fn=policies[i]==MLFQ_FIFO?pick_fifo:pick_shortest;}s->name="MLFQ";s->state=st;s->reset=reset;s->add=add;s->requeue=requeue;s->pick=pick;s->slice=slice;s->preempts=preempts;s->destroy=destroy;return s;}
Scheduler*mlfq_new_default(void){static const double q[]={4.0,8.0,16.0};static const MlfqPolicy p[]={MLFQ_FIFO,MLFQ_FIFO,MLFQ_FIFO};return mlfq_new(3,q,p);}
