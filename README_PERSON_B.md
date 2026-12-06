# Person B — CPU scheduling algorithms

## Files
- `rr.c`: Round Robin
- `srtf.c`: preemptive Shortest Remaining Time First (the preemptive form of SJF)
- `mlfq.c`: configurable Multilevel Feedback Queue
- `tests_b.c`: focused correctness tests for the three implementations
- `sched_h_additions.txt`: declarations to add to the team's existing `sched.h`
- `Makefile.patch`: exact build/test changes

Keep Person A's `fcfs.c`, simulator, generator, queue implementation, and existing `tests.c`.

## Constructors

```c
Scheduler *rr = rr_new(4.0);        /* 4 ms quantum */
Scheduler *srtf = srtf_new();
Scheduler *mlfq = mlfq_new_default();
```

Always release schedulers with `scheduler_free()`.

### MLFQ configuration

```c
const double quanta[] = {2.0, 4.0, 8.0};
const MlfqPolicy policies[] = {
    MLFQ_FIFO,
    MLFQ_SHORTEST_REMAINING,
    MLFQ_FIFO
};
Scheduler *mlfq = mlfq_new(3, quanta, policies);
```

The implementation allocates any positive number of levels. Each level stores a `pick_fn` function pointer; it points to either the FIFO picker or the shortest-remaining-time picker according to that level's configuration. Each level also has its own time quantum.

## MLFQ policy implemented

1. New processes enter the highest-priority level (level 0).
2. The scheduler always selects from the highest-priority nonempty level.
3. When a process consumes its full time quantum, it is demoted one level, unless already at the lowest level.
4. If a new process arrives in a higher-priority level while a lower-priority process is running, the running process is preempted and returned to its current level.
5. A process preempted by a higher-priority arrival is not demoted; demotion happens only on `LEFT_SLICE_END`.

Default configuration: three FIFO/RR levels with 4 ms, 8 ms, and 16 ms quanta.

This is one explicit conventional MLFQ policy. The lab handout specifies arbitrary queue count and per-queue function pointers, but does not specify aging, periodic priority boosts, or exact quantum values. If your instructor gave additional MLFQ rules elsewhere, those should override these defaults.

## Build

Add `rr.o srtf.o mlfq.o` to `CORE`. Add `tests_b` as shown in `Makefile.patch`, and run:

```bash
make clean
make
make test
```

`tests_b` checks RR rotation, the standard SRTF example and waiting-time result, MLFQ demotion/preemption, configurable per-level policies, and rejection of a zero RR quantum.
