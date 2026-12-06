# Person C: experiments, Excel file and plots

Build and test:  make && make test
Run experiments, build Excel + plots:  make results   (needs python3 with pandas, matplotlib, openpyxl)

- experiments.c: sweeps lambda = 0.5..12 (24 points), 500 processes, mean burst 80 ms,
  RR quantum 4 ms, MLFQ default (4/8/16 ms); median of 9 seeded runs per point.
- make_report.py: reads results/summary.csv, writes results/comparison.xlsx (3 sheets:
  Turnaround, Waiting, Response, each with data and a chart) and three PNG plots.
- results/raw.csv: all 864 runs. results/summary.csv: the medians.

Measured winners (24 of 24 points each): SRTF for turnaround and waiting, MLFQ for response.
