#include <stdlib.h>

#include "sched.h"

#define EPS 1e-7

void trace_init(Trace *t)
{
    t->seg = NULL;
    t->len = 0;
    t->cap = 0;
}

void trace_free(Trace *t)
{
    free(t->seg);
    trace_init(t);
}

static void trace_add(Trace *t, int pid, double start, double end)
{
    if (!t || end <= start)
        return;
    if (t->len && t->seg[t->len - 1].pid == pid && t->seg[t->len - 1].end >= start - EPS) {
        t->seg[t->len - 1].end = end;
        return;
    }
    if (t->len == t->cap) {
        size_t cap = t->cap ? t->cap * 2 : 64;
        Segment *seg = realloc(t->seg, cap * sizeof *seg);
        if (!seg)
            abort();
        t->seg = seg;
        t->cap = cap;
    }
    t->seg[t->len++] = (Segment){pid, start, end};
}

static void admit(Scheduler *s, Process *procs, size_t n, size_t *next, double now,
                  const Process *running, int *preempt)
{
    while (*next < n && procs[*next].arrival <= now + EPS) {
        Process *p = &procs[(*next)++];
        s->add(s, p, now);
        if (running && s->preempts && s->preempts(s, running, p))
            *preempt = 1;
    }
}

int simulate(Scheduler *s, Process *procs, size_t n, Trace *trace, Metrics *out)
{
    for (size_t i = 0; i < n; i++) {
        procs[i].remaining = procs[i].burst;
        procs[i].start = -1;
        procs[i].finish = -1;
        procs[i].level = 0;
    }
    s->reset(s);
    if (trace)
        trace->len = 0;

    double now = 0, run_from = 0, slice_end = INFINITY;
    size_t next = 0, done = 0;
    Process *run = NULL;
    int preempt = 0;

    admit(s, procs, n, &next, now, NULL, &preempt);

    while (done < n) {
        if (!run) {
            run = s->pick(s, now);
            if (!run) {
                if (next >= n)
                    return -1;
                if (procs[next].arrival > now)
                    now = procs[next].arrival;
                admit(s, procs, n, &next, now, NULL, &preempt);
                continue;
            }
            if (run->finish >= 0)
                return -1;
            if (run->start < 0)
                run->start = now;
            run_from = now;
            double sl = s->slice ? s->slice(s, run) : SLICE_NONE;
            if (!(sl > 0))
                return -1;
            slice_end = isinf(sl) ? INFINITY : now + sl;
        }

        double t_done = now + run->remaining;
        double t_arr = next < n ? procs[next].arrival : INFINITY;
        double t = fmin(t_done, fmin(t_arr, slice_end));
        if (t < now)
            t = now;
        run->remaining -= t - now;
        now = t;

        if (run->remaining <= EPS) {
            run->remaining = 0;
            run->finish = now;
            done++;
            trace_add(trace, run->pid, run_from, now);
            run = NULL;
            admit(s, procs, n, &next, now, NULL, &preempt);
            continue;
        }

        preempt = 0;
        admit(s, procs, n, &next, now, run, &preempt);
        if (now >= slice_end - EPS) {
            trace_add(trace, run->pid, run_from, now);
            s->requeue(s, run, LEFT_SLICE_END, now);
            run = NULL;
        } else if (preempt) {
            trace_add(trace, run->pid, run_from, now);
            s->requeue(s, run, LEFT_PREEMPTED, now);
            run = NULL;
        }
    }

    if (out)
        compute_metrics(procs, n, out);
    return 0;
}

double turnaround_of(const Process *p)
{
    return p->finish - p->arrival;
}

double waiting_of(const Process *p)
{
    double w = turnaround_of(p) - p->burst;
    return w < 0 && w > -EPS ? 0 : w;
}

double response_of(const Process *p)
{
    return p->start - p->arrival;
}

void compute_metrics(const Process *procs, size_t n, Metrics *out)
{
    *out = (Metrics){0};
    out->n = n;
    if (n == 0)
        return;
    for (size_t i = 0; i < n; i++) {
        out->avg_turnaround += turnaround_of(&procs[i]);
        out->avg_waiting += waiting_of(&procs[i]);
        out->avg_response += response_of(&procs[i]);
        out->busy += procs[i].burst;
        if (procs[i].finish > out->makespan)
            out->makespan = procs[i].finish;
    }
    out->avg_turnaround /= n;
    out->avg_waiting /= n;
    out->avg_response /= n;
}

static int cmp_double(const void *a, const void *b)
{
    double x = *(const double *)a, y = *(const double *)b;
    return (x > y) - (x < y);
}

double median(double *v, size_t n)
{
    if (n == 0)
        return NAN;
    qsort(v, n, sizeof *v, cmp_double);
    return n % 2 ? v[n / 2] : (v[n / 2 - 1] + v[n / 2]) / 2;
}
