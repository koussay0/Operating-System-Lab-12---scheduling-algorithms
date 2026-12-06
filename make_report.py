"""Person C: builds comparison.xlsx (3 sheets, data + chart each) and the three PNG plots
from results/summary.csv. Run via `make results` (or python3 make_report.py)."""
import pandas as pd
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from openpyxl import Workbook
from openpyxl.chart import LineChart, Reference

ALGS = ["FCFS", "RR", "SRTF", "MLFQ"]
METRICS = [("turnaround_ms", "Turnaround", "Average turnaround time (ms)"),
           ("waiting_ms", "Waiting", "Average waiting time (ms)"),
           ("response_ms", "Response", "Average response time (ms)")]
MEAN_BURST_S = 0.08

d = pd.read_csv("results/summary.csv")
wb = Workbook()
wb.remove(wb.active)
for col, sheet, ylabel in METRICS:
    pv = d.pivot(index="lambda", columns="algorithm", values=col)[ALGS]
    ws = wb.create_sheet(sheet)
    ws.append(["Arrival rate lambda (processes/s)", "Load (lambda x 80 ms)"] + ALGS)
    for lam, row in pv.iterrows():
        ws.append([lam, round(lam * MEAN_BURST_S, 3)] + [round(float(v), 4) for v in row])
    n = len(pv)
    ch = LineChart()
    ch.title = f"{sheet} time vs arrival rate (median of 9 runs)"
    ch.y_axis.title = ylabel
    ch.x_axis.title = "Arrival rate lambda (processes/s)"
    ch.height, ch.width = 11, 22
    ch.add_data(Reference(ws, min_col=3, max_col=6, min_row=1, max_row=n + 1), titles_from_data=True)
    ch.set_categories(Reference(ws, min_col=1, min_row=2, max_row=n + 1))
    ch.x_axis.delete = False
    ch.y_axis.delete = False
    ws.add_chart(ch, "H2")
    ws.column_dimensions["A"].width = 32
    ws.column_dimensions["B"].width = 22

    fig, ax = plt.subplots(figsize=(8, 5))
    for a, mk in zip(ALGS, "osd^"):
        ax.plot(pv.index, pv[a], marker=mk, ms=4, label=a)
    ax.set_xlabel("Arrival rate \u03bb (processes/s)")
    ax.set_ylabel(ylabel)
    ax.set_title(f"{sheet} time (median of 9 runs)")
    ax.grid(alpha=0.3)
    ax.legend()
    if col != "response_ms":
        ax.set_yscale("log")
    fig.tight_layout()
    fig.savefig(f"results/plot_{sheet.lower()}.png", dpi=150)
    plt.close(fig)
wb.save("results/comparison.xlsx")
print("wrote results/comparison.xlsx and 3 plots")
