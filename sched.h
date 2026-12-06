#ifndef SCHED_H
#define SCHED_H

#include <math.h>
#include <stddef.h>
#include <stdint.h>

/*
 * Shared interface for the scheduling project.
 * All times are in milliseconds (double).
 */

typedef struct {
    int pid;
    double arrival;
    double burst;
    double remaining;
    double start;   /* first time on the CPU, -1 until then */
    double finish;  /* -1 until done */
    int level;      /* free for the algorithm, e.g. the MLFQ queue index */
} Process;

/* Growable list of processes, used as a ready queue. */
typedef struct {
    Process **items;
    size_t len, cap;
} Queue;

void q_init(Queue *q);
void q_free(Queue *q);
void q_clear(Queue *q);
void q_push(Queue *q, Process *p);
Process *q_pop_front(Queue *q);
Process *q_remove_at(Queue *q, size_t i);
int q_empty(const Queue *q);

/* Why a process left the CPU without finishing. */
typedef enum {
    LEFT_PREEMPTED, /* a newly arrived process took the CPU */
    LEFT_SLICE_END  /* its time slice ran out */
} LeftReason;

#define SLICE_NONE INFINITY

/*
 * One scheduling algorithm. The simulator only calls these functions.
 * reset, add, requeue and pick are required; slice, preempts and destroy may be NULL.
 * state must come from malloc; scheduler_free calls destroy, then frees state and s.
 */
typedef struct Scheduler Scheduler;
struct Scheduler {
    const char *name;
    void *state;
    void (*destroy)(Scheduler *s);
    void (*reset)(Scheduler *s);
    void (*add)(Scheduler *s, Process *p, double now);
    void (*requeue)(Scheduler *s, Process *p, LeftReason why, double now);
    Process *(*pick)(Scheduler *s, double now);
    double (*slice)(Scheduler *s, const Process *p);
    int (*preempts)(Scheduler *s, const Process *running, const Process *arrived);
};

/* One stretch of CPU time, for Gantt charts and checks. */
typedef struct {
    int pid;
    double start, end;
} Segment;

typedef struct {
    Segment *seg;
    size_t len, cap;
} Trace;

void trace_init(Trace *t);
void trace_free(Trace *t);

typedef struct {
    size_t n;
    double avg_turnaround;
    double avg_waiting;
    double avg_response;
    double makespan;
    double busy;
} Metrics;

/*
 * Runs every process to completion under scheduler s.
 * procs must be sorted by arrival time; their run-time fields are reset first.
 * trace may be NULL. Returns 0 on success, -1 if the scheduler lost a process.
 */
int simulate(Scheduler *s, Process *procs, size_t n, Trace *trace, Metrics *out);

double turnaround_of(const Process *p);
double waiting_of(const Process *p);
double response_of(const Process *p);
void compute_metrics(const Process *procs, size_t n, Metrics *out);

/* Median of an array (the array is sorted in place). */
double median(double *v, size_t n);

/* Seeded random numbers, identical on every machine. */
typedef struct {
    uint64_t s;
} Rng;

void rng_seed(Rng *r, uint64_t seed);
double rng_uniform(Rng *r);
double rng_exp(Rng *r, double rate);

/*
 * Fills out[0..n-1]: inter-arrival times exponential with rate lambda_per_sec,
 * burst times exponential with mean mean_burst_ms. Sorted by arrival, pids 1..n.
 */
void gen_workload(Process *out, size_t n, double lambda_per_sec, double mean_burst_ms, uint64_t seed);

/* Example algorithm, a model for the others. */
Scheduler *fcfs_new(void);
void scheduler_free(Scheduler *s);

#endif

/* Person B: additional scheduling algorithms. */
Scheduler *rr_new(double quantum_ms);
Scheduler *srtf_new(void);

typedef enum {
    MLFQ_FIFO,
    MLFQ_SHORTEST_REMAINING
} MlfqPolicy;

Scheduler *mlfq_new(size_t levels, const double *quantums_ms,
                    const MlfqPolicy *policies);
Scheduler *mlfq_new_default(void);
