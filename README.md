# CPU Scheduling Simulator — Integrated Project (Persons A + B)

A Linux/C simulator for comparing FCFS, Round Robin (RR), preemptive Shortest Remaining Time First (SRTF), and Multilevel Feedback Queue (MLFQ).

## Build and test

```bash
make clean
make
make test
./demo 10 10 80 1
```

`make test` runs both Person A's simulator/generator tests and Person B's algorithm tests. The build uses C11 and enables `-Wall -Wextra -Wpedantic`.

## Algorithms and constructors

```c
Scheduler *fcfs = fcfs_new();
Scheduler *rr = rr_new(4.0);       /* time quantum in milliseconds */
Scheduler *srtf = srtf_new();
Scheduler *mlfq = mlfq_new_default();
```

Release each scheduler using `scheduler_free()`.

### Configuring MLFQ

```c
const double quanta[] = {2.0, 4.0, 8.0};
const MlfqPolicy policies[] = {
    MLFQ_FIFO,
    MLFQ_SHORTEST_REMAINING,
    MLFQ_FIFO
};
Scheduler *mlfq = mlfq_new(3, quanta, policies);
```

MLFQ accepts any positive number of levels. Each level has its own quantum and its own picker function pointer. The supported picker policies are FIFO and shortest remaining time.

## MLFQ policy used in this implementation

1. New processes enter level 0 (highest priority).
2. The scheduler chooses from the highest-priority nonempty queue.
3. A process that uses its entire quantum is demoted one level, unless already at the lowest level.
4. A process preempted by a newly arriving higher-priority process returns to its current level without demotion.
5. The default configuration has three FIFO levels with 4 ms, 8 ms, and 16 ms quanta.

The lab handout requires a configurable number of queues and a function pointer associated with each queue, but does not prescribe aging, priority boosts, or exact quantum values. Those are policy choices and can be adjusted if the instructor specifies additional rules.

## Source files

| File | Responsibility |
|---|---|
| `sched.h` | Shared process, queue, scheduler, metrics, and algorithm interfaces |
| `sim.c` | Event-driven simulation, trace, and metrics |
| `gen.c` | Seeded exponential workload generation |
| `queue.c` | Dynamic ready-queue operations |
| `fcfs.c` | First Come First Served (Person A) |
| `rr.c` | Round Robin (Person B) |
| `srtf.c` | Preemptive Shortest Remaining Time First (Person B) |
| `mlfq.c` | Configurable Multilevel Feedback Queue (Person B) |
| `tests.c` | Person A's simulator, generator, and test-scheduler checks |
| `tests_b.c` | Person B's RR, SRTF, and MLFQ correctness checks |
| `demo.c` | FCFS command-line demonstration |

## Interface notes

All times and time quanta are in milliseconds. The simulator calls `add`, `pick`, `requeue`, `slice`, and `preempts` through the shared `Scheduler` interface. Arrivals at a time-slice boundary are admitted before the expired process is requeued. The simulator resets process runtime fields and invokes the scheduler's `reset` callback before each run.

## Workload and experiments

```c
Process p[N];
gen_workload(p, N, lambda_per_sec, mean_burst_ms, seed);
Metrics m;
simulate(scheduler, p, N, NULL, &m);
```

Use the same generated workload (same seed) for every algorithm in a comparison. Keep utilization/load `lambda * mean_burst_ms / 1000` below 1 for a stable workload. For experimental curves, repeat runs with an odd number of seeds and report the median as required by the lab.
