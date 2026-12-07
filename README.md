# Comparing CPU Scheduling Algorithms (Lab 12)

A Linux/C project that compares four CPU scheduling algorithms on identical workloads and plots
the results: **FCFS**, **Round Robin (RR)**, **preemptive Shortest Job First (SRTF)** and a
**Multilevel Feedback Queue (MLFQ)**. It is not an xv6 project; it runs as an ordinary program
on Linux (Ubuntu/WSL).

Team roles:

| Person | Part |
|---|---|
| Ziyad | Simulator: process struct, event-driven clock, seeded workload generator, metrics, FCFS, ready queue |
| Fatima | Algorithms: RR, SRTF, MLFQ (function pointer per queue) and their tests |
| Koussay | Experiments: arrival-rate sweep, median of repeated runs, Excel file with 3 sheets, plots |

All times are in milliseconds.

## Quick start

```bash
unzip scheduling_project_final.zip
cd scheduling_project

make            # build the simulator, tests, demo and experiments
make test       # run both test suites
make results    # run the experiments and build the Excel file and plots
```

Needed: `gcc` and `make` (`sudo apt install build-essential`). `make results` also needs
Python 3 with `pandas`, `matplotlib` and `openpyxl`. If pip is blocked on your system, use a
virtual environment:

```bash
sudo apt install python3-pip python3-venv
python3 -m venv .venv
source .venv/bin/activate
pip install pandas matplotlib openpyxl
make results
```

Run these commands inside the project folder, not inside an xv6 folder.

## Make targets

| Target | What it does |
|---|---|
| `make` | Builds `demo`, `tests_a`, `tests_b` and `experiments` (C11, `-Wall -Wextra -Wpedantic`) |
| `make test` | Runs `tests_a` (simulator and generator) and `tests_b` (RR, SRTF, MLFQ). Expected: "all tests passed" and "Person B algorithm tests passed" |
| `make results` | Runs `./experiments`, then `python3 make_report.py` |
| `make clean` | Removes the built programs (results are kept) |

## Running the experiments

```bash
make results
```

Or step by step:

```bash
make experiments
mkdir -p results
./experiments                 # writes results/raw.csv and results/summary.csv
python3 make_report.py        # writes results/comparison.xlsx and the PNG plots
```

The `results/` folder must exist before `./experiments` runs. It takes a few seconds.
To view the files from WSL in Windows, run `explorer.exe results`.

### What the experiment does

| Setting | Value |
|---|---|
| x-axis | Arrival rate lambda = 0.5, 1.0, ..., 12.0 processes/s (24 points) |
| Load (lambda x mean burst) | 0.04 to 0.96, kept below 1 so the queue stays finite |
| Arrivals | Exponential inter-arrival times with rate lambda |
| Bursts | Exponential, mean 80 ms |
| Processes per run | 500 |
| Runs per point | 9 (an odd number); the median is reported |
| Seeds | 1000 to 1008, the same for all four algorithms so they see identical workloads |
| RR quantum | 4 ms |
| MLFQ | 3 levels, quanta 4/8/16 ms, FIFO at each level |

For every point the experiment generates the workload from a seed, runs each algorithm on it, and
records average turnaround, waiting and response time. The median over the 9 seeds is taken per
algorithm and metric. To change the sweep, edit the `#define` values at the top of `experiments.c`
(`NPOINTS`, `NRUNS`, `NPROC`, `MEAN_BURST`, `RR_QUANTUM`) and rerun `make results`.

### Output files

| File | Contents |
|---|---|
| `results/raw.csv` | All individual runs (24 rates x 9 seeds x 4 algorithms = 864 rows) |
| `results/summary.csv` | The median values used in the plots (96 rows) |
| `results/comparison.xlsx` | Three sheets, Turnaround, Waiting and Response, each with the data and a line chart |
| `results/plot_turnaround.png`, `plot_waiting.png`, `plot_response.png` | The three plots (turnaround and waiting use a log y-axis) |

### Measured results

| Criterion | Winner | Notes |
|---|---|---|
| Turnaround time | SRTF, at all 24 points | At lambda = 12/s: SRTF 335 ms, FCFS 1048 ms, MLFQ 1090 ms, RR 1096 ms |
| Waiting time | SRTF, at all 24 points | At lambda = 12/s: SRTF 255 ms, FCFS 968 ms, MLFQ 1013 ms, RR 1019 ms |
| Response time | MLFQ, at all 24 points | At lambda = 12/s: MLFQ 0.1 ms, RR 49 ms, SRTF 197 ms, FCFS 968 ms |

At low load all algorithms are close. Near saturation the last point (load 0.96) is the most variable.

## Using the simulator directly

```bash
./demo 10 10 80 1     # 10 processes, lambda = 10/s, mean burst 80 ms, seed 1 (runs FCFS)
```

```c
Process p[N];
gen_workload(p, N, lambda_per_sec, mean_burst_ms, seed);
Scheduler *s = rr_new(4.0);       /* or fcfs_new(), srtf_new(), mlfq_new_default() */
Metrics m;
simulate(s, p, N, NULL, &m);      /* m.avg_turnaround, m.avg_waiting, m.avg_response */
scheduler_free(s);
```

Use the same seed for every algorithm in a comparison. Keep lambda x mean burst / 1000 below 1.
`median()` returns the middle value of an array (it sorts the array in place).

## Process attributes and metrics

`struct Process` (in `sched.h`) holds only what the schedulers need: `pid`, `arrival`, `burst`,
`remaining`, `start` (first time on the CPU, -1 until then), `finish` (-1 until done) and `level`
(the MLFQ queue index).

- Turnaround = finish - arrival
- Waiting = turnaround - burst
- Response = start - arrival

## Algorithms

```c
Scheduler *fcfs  = fcfs_new();
Scheduler *rr    = rr_new(4.0);         /* quantum in ms */
Scheduler *srtf  = srtf_new();
Scheduler *mlfq  = mlfq_new_default();
```

Release each scheduler with `scheduler_free()`. Every algorithm fills in the same interface:
`reset`, `add` (a process arrives), `requeue` (it left the CPU early), `pick` (choose the next
process), and optionally `slice` (time slice length, for RR and MLFQ), `preempts` (should a new
arrival take the CPU, used by SRTF and MLFQ) and `destroy`.

- **FCFS:** non-preemptive, runs processes in arrival order.
- **RR:** fixed quantum, an unfinished process goes to the back of the queue.
- **SRTF:** the process with the least remaining time runs; a shorter new arrival preempts.
- **MLFQ:** multiple queues, each with its own quantum and its own picker function pointer
  (FIFO or shortest remaining time).

### Configuring MLFQ

```c
const double quanta[] = {2.0, 4.0, 8.0};
const MlfqPolicy policies[] = { MLFQ_FIFO, MLFQ_SHORTEST_REMAINING, MLFQ_FIFO };
Scheduler *mlfq = mlfq_new(3, quanta, policies);
```

Any positive number of levels is allowed.

### MLFQ policy implemented

1. New processes enter level 0 (highest priority).
2. The scheduler picks from the highest-priority nonempty queue.
3. A process that uses its whole quantum is demoted one level, unless already at the lowest level.
4. A process preempted by a higher-priority arrival returns to its current level without demotion.
5. The default is three FIFO levels with 4 ms, 8 ms and 16 ms quanta.

The lab handout asks for any number of queues with a function pointer per queue, but does not
specify aging, priority boosts or exact quanta. Those are our policy choices. The RR and MLFQ
quanta are kept constant across all experiments.

### Simulator rules

- If a process arrives exactly when another's time slice ends, the new arrival is admitted first.
- The simulator resets the run-time fields and calls the scheduler's `reset` before each run.

## Source files

| File | Responsibility |
|---|---|
| `sched.h` | Shared process, queue, scheduler, metrics and algorithm interfaces |
| `sim.c` | Event-driven simulation, trace and metrics |
| `gen.c` | Seeded exponential workload generator |
| `queue.c` | Dynamic ready-queue operations |
| `fcfs.c` | First Come First Served |
| `rr.c` | Round Robin |
| `srtf.c` | Preemptive Shortest Remaining Time First |
| `mlfq.c` | Configurable Multilevel Feedback Queue |
| `tests.c` | Simulator, generator and test-scheduler checks |
| `tests_b.c` | RR, SRTF and MLFQ correctness checks |
| `demo.c` | Command-line demonstration (FCFS) |
| `experiments.c` | Experiment driver: sweep, repeated runs, medians, CSV output |
| `make_report.py` | Builds `comparison.xlsx` and the three PNG plots |
| `Makefile` | Build, test and results targets |
| `results/` | Raw data, medians, Excel file and plots |

## Testing

- `tests_a` (from `tests.c`): simulator, generator statistics and metrics.
- `tests_b` (from `tests_b.c`): RR rotation, the standard SRTF example, MLFQ demotion and
  preemption, configurable per-level policies, rejection of a zero RR quantum.
- On the experiment results: turnaround minus waiting is the same for every algorithm in each run,
  response never exceeds waiting, and for FCFS waiting equals response.

## Troubleshooting

- `make: *** No rule to make target`: you are not in the project folder; run `pwd` and `ls`.
- `No such file or directory: results/raw.csv`: create the folder with `mkdir -p results`.
- `ModuleNotFoundError` in `make_report.py`: install the packages (see Quick start).
- Build errors about the Makefile or `vectors.pl`: you are inside an xv6 folder, not this project.
