#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "sched.h"

static int failures = 0;

#define CHECK(cond, ...)                         \
    do {                                         \
        if (!(cond)) {                           \
            failures++;                          \
            printf("FAIL %s:%d: ", __FILE__, __LINE__); \
            printf(__VA_ARGS__);                 \
            printf("\n");                        \
        }                                        \
    } while (0)

#define NEAR(a, b) (fabs((a) - (b)) < 1e-6)

/* Test-only schedulers that exercise the simulator's slice and preemption paths.
   The real RR and SRTF are Person B's. */

typedef struct {
    Queue q;
    double quantum;
} RrState;

static void rr_reset(Scheduler *s) { q_clear(&((RrState *)s->state)->q); }
static void rr_add(Scheduler *s, Process *p, double now) { (void)now; q_push(&((RrState *)s->state)->q, p); }
static void rr_requeue(Scheduler *s, Process *p, LeftReason w, double now) { (void)w; (void)now; q_push(&((RrState *)s->state)->q, p); }
static Process *rr_pick(Scheduler *s, double now) { (void)now; return q_pop_front(&((RrState *)s->state)->q); }
static double rr_slice(Scheduler *s, const Process *p) { (void)p; return ((RrState *)s->state)->quantum; }
static void rr_destroy(Scheduler *s) { q_free(&((RrState *)s->state)->q); }

static Scheduler *test_rr_new(double quantum)
{
    Scheduler *s = calloc(1, sizeof *s);
    RrState *st = malloc(sizeof *st);
    q_init(&st->q);
    st->quantum = quantum;
    *s = (Scheduler){.name = "test-RR", .state = st, .destroy = rr_destroy, .reset = rr_reset,
                     .add = rr_add, .requeue = rr_requeue, .pick = rr_pick, .slice = rr_slice};
    return s;
}

static Process *srtf_pick(Scheduler *s, double now)
{
    (void)now;
    Queue *q = s->state;
    if (q_empty(q))
        return NULL;
    size_t best = 0;
    for (size_t i = 1; i < q->len; i++) {
        Process *a = q->items[i], *b = q->items[best];
        if (a->remaining < b->remaining - 1e-9 ||
            (fabs(a->remaining - b->remaining) <= 1e-9 && a->arrival < b->arrival))
            best = i;
    }
    return q_remove_at(q, best);
}
static int srtf_preempts(Scheduler *s, const Process *running, const Process *arrived)
{
    (void)s;
    return arrived->remaining < running->remaining - 1e-9;
}

static Scheduler *test_srtf_new(void)
{
    Scheduler *s = fcfs_new();
    s->name = "test-SRTF";
    s->pick = srtf_pick;
    s->preempts = srtf_preempts;
    return s;
}

static size_t make(Process *p, const double (*spec)[2], size_t n)
{
    for (size_t i = 0; i < n; i++)
        p[i] = (Process){.pid = (int)i + 1, .arrival = spec[i][0], .burst = spec[i][1]};
    return n;
}

static void check_finish(const char *name, const Process *p, const double *finish, size_t n)
{
    for (size_t i = 0; i < n; i++)
        CHECK(NEAR(p[i].finish, finish[i]), "%s: P%d finished at %.3f, expected %.3f",
              name, p[i].pid, p[i].finish, finish[i]);
}

static void test_fcfs_textbook(void)
{
    const double spec[][2] = {{0, 24}, {1, 3}, {2, 3}};
    Process p[3];
    size_t n = make(p, spec, 3);
    Scheduler *s = fcfs_new();
    Metrics m;
    Trace t;
    trace_init(&t);
    CHECK(simulate(s, p, n, &t, &m) == 0, "fcfs textbook failed to run");
    check_finish("FCFS", p, (double[]){24, 27, 30}, n);
    CHECK(NEAR(m.avg_waiting, (0 + 23 + 25) / 3.0), "FCFS avg waiting %.4f", m.avg_waiting);
    CHECK(NEAR(m.avg_turnaround, (24 + 26 + 28) / 3.0), "FCFS avg turnaround %.4f", m.avg_turnaround);
    CHECK(NEAR(m.avg_response, m.avg_waiting), "FCFS response should equal waiting");
    CHECK(t.len == 3 && t.seg[0].pid == 1 && t.seg[1].pid == 2 && t.seg[2].pid == 3, "FCFS Gantt order");
    trace_free(&t);
    scheduler_free(s);
}

static void test_idle_gap(void)
{
    const double spec[][2] = {{0, 2}, {5, 3}};
    Process p[2];
    size_t n = make(p, spec, 2);
    Scheduler *s = fcfs_new();
    Metrics m;
    CHECK(simulate(s, p, n, NULL, &m) == 0, "idle gap failed");
    check_finish("idle gap", p, (double[]){2, 8}, n);
    CHECK(NEAR(p[1].start, 5), "P2 must start when it arrives, got %.3f", p[1].start);
    CHECK(NEAR(m.avg_waiting, 0), "no waiting expected, got %.4f", m.avg_waiting);
    scheduler_free(s);
}

static void test_late_first_arrival(void)
{
    const double spec[][2] = {{10, 4}};
    Process p[1];
    make(p, spec, 1);
    Scheduler *s = fcfs_new();
    Metrics m;
    CHECK(simulate(s, p, 1, NULL, &m) == 0, "late arrival failed");
    CHECK(NEAR(p[0].start, 10) && NEAR(p[0].finish, 14), "late arrival start %.3f finish %.3f", p[0].start, p[0].finish);
    scheduler_free(s);
}

static void test_rr_textbook(void)
{
    const double spec[][2] = {{0, 24}, {0, 3}, {0, 3}};
    Process p[3];
    size_t n = make(p, spec, 3);
    Scheduler *s = test_rr_new(4);
    Metrics m;
    CHECK(simulate(s, p, n, NULL, &m) == 0, "rr failed");
    check_finish("RR q=4", p, (double[]){30, 7, 10}, n);
    CHECK(NEAR(m.avg_waiting, 17 / 3.0), "RR avg waiting %.4f, expected 5.667", m.avg_waiting);
    CHECK(NEAR(p[2].start, 7), "P3 first runs at 7, got %.3f", p[2].start);
    scheduler_free(s);
}

static void test_rr_arrival_at_slice_end(void)
{
    const double spec[][2] = {{0, 5}, {1, 3}, {2, 1}};
    Process p[3];
    size_t n = make(p, spec, 3);
    Scheduler *s = test_rr_new(2);
    Trace t;
    trace_init(&t);
    CHECK(simulate(s, p, n, &t, NULL) == 0, "rr tie failed");
    check_finish("RR tie", p, (double[]){9, 8, 5}, n);
    int order[] = {1, 2, 3, 1, 2, 1};
    CHECK(t.len == 6, "RR tie: %zu segments, expected 6", t.len);
    for (size_t i = 0; i < t.len && i < 6; i++)
        CHECK(t.seg[i].pid == order[i], "RR tie segment %zu is P%d, expected P%d", i, t.seg[i].pid, order[i]);
    trace_free(&t);
    scheduler_free(s);
}

static void test_srtf_textbook(void)
{
    const double spec[][2] = {{0, 8}, {1, 4}, {2, 9}, {3, 5}};
    Process p[4];
    size_t n = make(p, spec, 4);
    Scheduler *s = test_srtf_new();
    Metrics m;
    CHECK(simulate(s, p, n, NULL, &m) == 0, "srtf failed");
    check_finish("SRTF", p, (double[]){17, 5, 26, 10}, n);
    CHECK(NEAR(m.avg_waiting, 6.5), "SRTF avg waiting %.4f, expected 6.5", m.avg_waiting);
    scheduler_free(s);
}

static void drop_requeue(Scheduler *s, Process *p, LeftReason w, double now)
{
    (void)s;
    (void)p;
    (void)w;
    (void)now;
}

static void test_bad_scheduler_detected(void)
{
    const double spec[][2] = {{0, 3}, {1, 3}};
    Process p[2];
    size_t n = make(p, spec, 2);
    Scheduler *lossy = test_rr_new(1);
    lossy->requeue = drop_requeue;
    CHECK(simulate(lossy, p, n, NULL, NULL) == -1, "a scheduler that loses processes must be reported");
    scheduler_free(lossy);
}

static void check_invariants(const char *name, Process *p, size_t n, const Trace *t)
{
    double *ran = calloc(n + 1, sizeof *ran);
    for (size_t i = 0; i < t->len; i++) {
        const Segment *g = &t->seg[i];
        CHECK(g->end > g->start, "%s: empty segment", name);
        if (i)
            CHECK(g->start >= t->seg[i - 1].end - 1e-6, "%s: segments overlap at %zu", name, i);
        CHECK(g->start >= p[g->pid - 1].arrival - 1e-6, "%s: P%d ran before arriving", name, g->pid);
        ran[g->pid] += g->end - g->start;
    }
    for (size_t i = 0; i < n; i++) {
        CHECK(fabs(ran[p[i].pid] - p[i].burst) < 1e-5, "%s: P%d ran %.6f of %.6f", name, p[i].pid, ran[p[i].pid], p[i].burst);
        CHECK(p[i].start >= p[i].arrival - 1e-9, "%s: P%d starts before arrival", name, p[i].pid);
        CHECK(turnaround_of(&p[i]) >= p[i].burst - 1e-6, "%s: P%d turnaround below burst", name, p[i].pid);
        CHECK(waiting_of(&p[i]) >= -1e-6 && response_of(&p[i]) >= -1e-9, "%s: P%d negative time", name, p[i].pid);
        CHECK(response_of(&p[i]) <= waiting_of(&p[i]) + 1e-6, "%s: P%d response above waiting", name, p[i].pid);
    }
    for (size_t i = 0; i + 1 < t->len; i++) {
        double gap_from = t->seg[i].end, gap_to = t->seg[i + 1].start;
        if (gap_to - gap_from < 1e-6)
            continue;
        for (size_t k = 0; k < n; k++)
            CHECK(!(p[k].arrival <= gap_from + 1e-6 && p[k].finish > gap_from + 1e-6),
                  "%s: CPU idle at %.4f while P%d was ready", name, gap_from, p[k].pid);
    }
    free(ran);
}

static void test_random_workloads(void)
{
    const size_t n = 5000;
    Process *p = malloc(n * sizeof *p);
    Scheduler *scheds[] = {fcfs_new(), test_rr_new(4), test_rr_new(0.5), test_srtf_new()};
    double lambdas[] = {2, 10, 20, 50};
    Trace t;
    trace_init(&t);
    for (size_t li = 0; li < 4; li++) {
        for (uint64_t seed = 1; seed <= 3; seed++) {
            gen_workload(p, n, lambdas[li], 40, seed);
            double fcfs_wait = 0, srtf_wait = 0;
            for (size_t si = 0; si < 4; si++) {
                Metrics m;
                CHECK(simulate(scheds[si], p, n, &t, &m) == 0, "%s failed on random workload", scheds[si]->name);
                check_invariants(scheds[si]->name, p, n, &t);
                if (si == 0)
                    fcfs_wait = m.avg_waiting;
                if (si == 3)
                    srtf_wait = m.avg_waiting;
            }
            CHECK(srtf_wait <= fcfs_wait + 1e-6, "SRTF waiting %.3f should not exceed FCFS %.3f (lambda %.0f)",
                  srtf_wait, fcfs_wait, lambdas[li]);
        }
    }
    trace_free(&t);
    for (size_t si = 0; si < 4; si++)
        scheduler_free(scheds[si]);
    free(p);
}

static void test_generator(void)
{
    const size_t n = 200000;
    Process *a = malloc(n * sizeof *a), *b = malloc(n * sizeof *b);
    gen_workload(a, n, 10, 40, 42);
    gen_workload(b, n, 10, 40, 42);
    CHECK(memcmp(a, b, n * sizeof *a) == 0, "same seed must give the same workload");
    gen_workload(b, n, 10, 40, 43);
    CHECK(a[0].arrival != b[0].arrival, "different seeds must differ");

    double mean_gap = a[n - 1].arrival / n, mean_burst = 0, below_mean = 0;
    for (size_t i = 0; i < n; i++) {
        mean_burst += a[i].burst;
        if (i)
            CHECK(a[i].arrival >= a[i - 1].arrival, "arrivals must be sorted");
        CHECK(a[i].pid == (int)i + 1 && a[i].burst > 0, "bad generated process %zu", i);
    }
    mean_burst /= n;
    for (size_t i = 0; i < n; i++)
        below_mean += a[i].burst < mean_burst;
    CHECK(fabs(mean_gap - 100) < 1.5, "mean inter-arrival %.3f ms, expected 100 for lambda 10/s", mean_gap);
    CHECK(fabs(mean_burst - 40) < 0.6, "mean burst %.3f ms, expected 40", mean_burst);
    CHECK(fabs(below_mean / n - 0.632) < 0.01, "%.3f of bursts below the mean, exponential gives 0.632", below_mean / n);
    printf("generator: mean gap %.2f ms (100), mean burst %.2f ms (40), share below mean %.3f (0.632)\n",
           mean_gap, mean_burst, below_mean / n);
    free(a);
    free(b);
}

static void test_median(void)
{
    double v[] = {5, 1, 9, 3, 7};
    CHECK(NEAR(median(v, 5), 5), "median of 5");
    double w[] = {4, 1, 3, 2};
    CHECK(NEAR(median(w, 4), 2.5), "median of 4");
}

int main(void)
{
    test_fcfs_textbook();
    test_idle_gap();
    test_late_first_arrival();
    test_rr_textbook();
    test_rr_arrival_at_slice_end();
    test_srtf_textbook();
    test_bad_scheduler_detected();
    test_generator();
    test_median();
    test_random_workloads();
    if (failures) {
        printf("%d check(s) failed\n", failures);
        return 1;
    }
    printf("all tests passed\n");
    return 0;
}
