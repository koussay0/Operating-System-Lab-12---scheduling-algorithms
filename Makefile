CC = gcc
CFLAGS = -std=c11 -O2 -Wall -Wextra -Wpedantic
LIB = sim.c gen.c queue.c fcfs.c rr.c srtf.c mlfq.c
ALG = $(LIB)

all: demo tests_a tests_b experiments

demo: demo.c $(ALG)
	$(CC) $(CFLAGS) -o $@ demo.c $(ALG) -lm
tests_a: tests.c sim.c gen.c queue.c fcfs.c
	$(CC) $(CFLAGS) -o $@ tests.c sim.c gen.c queue.c fcfs.c -lm
tests_b: tests_b.c $(ALG)
	$(CC) $(CFLAGS) -o $@ tests_b.c $(ALG) -lm
experiments: experiments.c $(ALG)
	$(CC) $(CFLAGS) -o $@ experiments.c $(ALG) -lm

test: tests_a tests_b
	./tests_a
	./tests_b

# Runs the experiments and builds comparison.xlsx and the three PNG plots.
results: experiments
	./experiments results/raw.csv results/summary.csv
	python3 make_report.py

clean:
	rm -f demo tests_a tests_b experiments
