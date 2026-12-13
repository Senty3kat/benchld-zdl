#!/usr/bin/env python3
"""Run c6xzdl over the hardware A/B points from BenchLd 0.06.

Writes tools/calibration.csv with cycles/block, load, stall and cache counters.
The emulator is a proxy, not the hardware authority.
"""
import csv
import re
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
ZDL = Path(r"C:\zoom\zdlnew\BenchLd.ZDL")
IN_WAV = Path(r"C:\zoom\dialup-builds\EXPR031_CHECK\in.wav")
EMU = Path(r"C:\zoom\senty3kat\emulator\build\c6xzdl.exe")
OUT = ROOT / "tools" / "calibration.csv"
TMP = Path(r"C:\zoom\dialup-builds\BENCHLD_CHECK\cal.f32")

CASES = []
for m in [0, 1000, 2000, 2500, 2800, 3000, 4000]:
    CASES.append(("A_mem", [4000, m, 100, 0, 0]))
for w in [0, 40, 50, 60, 70, 80, 100]:
    CASES.append(("B_write", [4000, 0, 100, w, 0]))
for a in [0, 1000, 2000, 2300, 2500, 3000]:
    CASES.append(("C_alu", [a, 4000, 100, 0, 0]))
for s in [100, 200, 249, 250, 300, 400]:
    CASES.append(("D_stride", [0, 4000, s, 0, 0]))
for w in [0, 40, 60, 80, 100]:
    CASES.append(("E_write_only", [0, 0, 100, w, 0]))


def grab(pattern, text, default="-"):
    m = re.search(pattern, text)
    return m.group(1) if m else default


def main():
    OUT.parent.mkdir(parents=True, exist_ok=True)
    rows = []
    for name, ui in CASES:
        proc = subprocess.run(
            [str(EMU), str(ZDL), str(IN_WAV), str(TMP),
             *(str(v) for v in ui), "--cachepen", "5:3:385:40"],
            capture_output=True, text=True,
        )
        text = proc.stdout + "\n" + proc.stderr
        rows.append([
            name, *ui,
            grab(r"cycles/block min=\d+ avg=([\d.]+)", text),
            grab(r"load avg=([\d.]+)%", text),
            grab(r"stall (\d+) cycles", text),
            grab(r"L1D (\d+)/", text),
            grab(r"L2 (\d+)/", text),
        ])
    with OUT.open("w", newline="", encoding="utf-8") as f:
        w = csv.writer(f)
        w.writerow(["group", "ALU", "MEM", "STRIDE", "WRITE", "MIX",
                    "cycles", "load_pct", "stall", "L1D", "L2"])
        w.writerows(rows)
    print(f"wrote {OUT} ({len(rows)} rows)")


if __name__ == "__main__":
    main()
