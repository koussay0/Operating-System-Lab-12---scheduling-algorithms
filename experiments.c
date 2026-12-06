#include <stdio.h>
#include <stdlib.h>
#include "sched.h"

/* Person C: experiment driver. Sweeps the arrival rate, runs every algorithm on the
 * same seeded workloads, and reports the median of NRUNS runs per point. */
#define NPOINTS 24
#define NRUNS 9          /* odd, so the median is an actual run */
#define NPROC 500
#define MEAN_BURST 80.0  /* ms */
#define RR_QUANTUM 4.0   /* ms */

static Scheduler *make(int a)
{
    switch (a) {
    case 0: return fcfs_new();
    case 1: return rr_new(RR_QUANTUM);
    case 2: return srtf_new();
    default: return mlfq_new_default();
    }
}

int main(int argc, char **argv)
{
    const char *names[4] = {"FCFS", "RR", "SRTF", "MLFQ"};
    FILE *raw = fopen(argc > 1 ? argv[1] : "results/raw.csv", "w");
    FILE *sum = fopen(argc > 2 ? argv[2] : "results/summary.csv", "w");
    if (!raw || !sum) { fprintf(stderr, "cannot open output files\n"); return 1; }
    fprintf(raw, "lambda,load,seed,algorithm,turnaround_ms,waiting_ms,response_ms\n");
    fprintf(sum, "lambda,load,algorithm,turnaround_ms,waiting_ms,response_ms\n");
    Process *p = malloc(NPROC * sizeof *p);
    if (!p) return 1;

    for (int pt = 0; pt < NPOINTS; pt++) {
        double lambda = 0.5 * (pt + 1);
        double load = lambda * MEAN_BURST / 1000.0;
        double ta[4][NRUNS], wt[4][NRUNS], rs[4][NRUNS];
        for (int r = 0; r < NRUNS; r++) {
            uint64_t seed = 1000 + (uint64_t)r;
            for (int a = 0; a < 4; a++) {
                gen_workload(p, NPROC, lambda, MEAN_BURST, seed);
                Scheduler *s = make(a);
                Metrics m;
                if (!s || simulate(s, p, NPROC, NULL, &m) != 0) { fprintf(stderr, "simulation failed\n"); return 1; }
                ta[a][r] = m.avg_turnaround; wt[a][r] = m.avg_waiting; rs[a][r] = m.avg_response;
                fprintf(raw, "%.2f,%.3f,%llu,%s,%.4f,%.4f,%.4f\n", lambda, load,
                        (unsigned long long)seed, names[a], m.avg_turnaround, m.avg_waiting, m.avg_response);
                scheduler_free(s);
            }
        }
        for (int a = 0; a < 4; a++)
            fprintf(sum, "%.2f,%.3f,%s,%.4f,%.4f,%.4f\n", lambda, load, names[a],
                    median(ta[a], NRUNS), median(wt[a], NRUNS), median(rs[a], NRUNS));
    }
    free(p); fclose(raw); fclose(sum);
    return 0;
}
