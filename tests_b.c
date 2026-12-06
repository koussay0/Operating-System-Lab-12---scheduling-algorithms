#include <stdio.h>
#include <math.h>
#include "sched.h"
#define CHECK(c) do { if (!(c)) { fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#c); return 1; } } while (0)
static void init(Process *p, int pid, double arrival, double burst)
{ *p = (Process){.pid=pid,.arrival=arrival,.burst=burst}; }
int main(void)
{
    Metrics m;
    Process rrp[3];
    init(&rrp[0],1,0,5); init(&rrp[1],2,0,3); init(&rrp[2],3,0,1);
    Scheduler *s=rr_new(2.0); CHECK(s != NULL);
    CHECK(simulate(s,rrp,3,NULL,&m)==0);
    CHECK(fabs(rrp[2].finish-5.0)<1e-7);
    scheduler_free(s);

    Process sp[4];
    init(&sp[0],1,0,8); init(&sp[1],2,1,4); init(&sp[2],3,2,9); init(&sp[3],4,3,5);
    s=srtf_new(); CHECK(s != NULL); CHECK(simulate(s,sp,4,NULL,&m)==0);
    CHECK(fabs(sp[1].finish-5.0)<1e-7);
    CHECK(fabs(sp[3].finish-10.0)<1e-7);
    CHECK(fabs(sp[0].finish-17.0)<1e-7);
    CHECK(fabs(m.avg_waiting-6.5)<1e-7);
    scheduler_free(s);

    /* P1 is demoted after its first quantum. P2 arrives while P1 is in
       the lower queue and must preempt it by entering level zero. */
    Process mp[2]; init(&mp[0],1,0,8); init(&mp[1],2,3,1);
    const double quanta[]={2.0,4.0};
    const MlfqPolicy policies[]={MLFQ_FIFO,MLFQ_SHORTEST_REMAINING};
    s=mlfq_new(2,quanta,policies); CHECK(s != NULL);
    CHECK(simulate(s,mp,2,NULL,&m)==0);
    CHECK(fabs(mp[1].finish-4.0)<1e-7);
    CHECK(fabs(mp[0].finish-9.0)<1e-7);
    scheduler_free(s);

    s=mlfq_new_default(); CHECK(s != NULL); scheduler_free(s);
    CHECK(rr_new(0.0)==NULL);
    puts("Person B algorithm tests passed");
    return 0;
}
