#include <stdio.h>
#include <stdlib.h>

#include "sched.h"

int main(int argc, char **argv)
{
    size_t n = argc > 1 ? strtoul(argv[1], NULL, 10) : 10;
    double lambda = argc > 2 ? atof(argv[2]) : 10;
    double mean_burst = argc > 3 ? atof(argv[3]) : 80;
    uint64_t seed = argc > 4 ? strtoull(argv[4], NULL, 10) : 1;

    if (n == 0 || lambda <= 0 || mean_burst <= 0) {
        fprintf(stderr, "usage: %s [processes] [lambda per sec] [mean burst ms] [seed]\n", argv[0]);
        return 2;
    }

    Process *p = malloc(n * sizeof *p);
    gen_workload(p, n, lambda, mean_burst, seed);

    Scheduler *s = fcfs_new();
    Trace t;
    trace_init(&t);
    Metrics m;
    if (simulate(s, p, n, &t, &m) != 0) {
        fprintf(stderr, "simulation failed\n");
        return 1;
    }

    printf("%zu processes, lambda %.2f/s, mean burst %.2f ms, load %.2f, seed %llu, %s\n",
           n, lambda, mean_burst, lambda * mean_burst / 1000, (unsigned long long)seed, s->name);
    if (n <= 20) {
        printf("%4s %10s %10s %10s %10s %10s %10s %10s\n",
               "pid", "arrival", "burst", "start", "finish", "turnaround", "waiting", "response");
        for (size_t i = 0; i < n; i++)
            printf("%4d %10.2f %10.2f %10.2f %10.2f %10.2f %10.2f %10.2f\n", p[i].pid, p[i].arrival,
                   p[i].burst, p[i].start, p[i].finish, turnaround_of(&p[i]), waiting_of(&p[i]),
                   response_of(&p[i]));
        printf("Gantt:");
        for (size_t i = 0; i < t.len; i++)
            printf(" P%d[%.1f-%.1f]", t.seg[i].pid, t.seg[i].start, t.seg[i].end);
        printf("\n");
    }
    printf("avg turnaround %.3f ms, avg waiting %.3f ms, avg response %.3f ms, CPU busy %.1f%%\n",
           m.avg_turnaround, m.avg_waiting, m.avg_response, 100 * m.busy / m.makespan);

    trace_free(&t);
    scheduler_free(s);
    free(p);
    return 0;
}
