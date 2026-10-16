"""Run undrained (total stress J2) triaxial paths with triaxial.i and plot them in the p-q plane,
against the undrained effective path of the MC sand (../Perfect-Plasticity-MC/out/pconst_100.csv).

Each path is a set of command-line overrides of triaxial.i:
  p0      initial isotropic TOTAL stress = cell pressure (Pa); su stays fixed by p'0 = 100 kPa
  K       d(sigma_r)/d(sigma_a): 0 = conventional triaxial
  eps_max final axial strain (< 0 compression, > 0 extension)
The first point with f_j2 >= 0 (stress on the yield surface) is marked on the plot.

Usage (from any directory, with the moose-env Python):
  python run_paths.py            # run all paths, then plot
  python run_paths.py --plot     # plot existing CSV files only
"""
import math
import pathlib
import subprocess
import sys

import matplotlib

matplotlib.use("Agg")  # file output only, no display needed
import matplotlib.pyplot as plt
import pandas as pd

HERE = pathlib.Path(__file__).resolve().parent
APP = HERE.parents[3] / "redback-opt"
OUT = HERE / "out"
MC_UNDRAINED = HERE.parent / "Perfect-Plasticity-MC" / "out" / "pconst_100.csv"

# name: (label, overrides)
PATHS = {
    "ctc_100": ("J2 CTC, cell pressure 100 kPa", dict(p0=100e3, K=0, eps_max=-0.05, n_steps=200)),
    "ctc_200": ("J2 CTC, cell pressure 200 kPa", dict(p0=200e3, K=0, eps_max=-0.05, n_steps=200)),
    "te_100": ("J2 extension (TE), cell pressure 100 kPa", dict(p0=100e3, K=0, eps_max=0.05, n_steps=200)),
}

# drained MC sand and consolidation stress of triaxial.i
C, PHI, P0_EFF = 1e3, math.radians(30), 100e3
S = math.sin(PHI)
SU = 3 * (C * math.cos(PHI) + P0_EFF * S) / (3 - S)  # undrained MC strength in compression


def run(name, overrides):
    OUT.mkdir(exist_ok=True)
    args = [f"{k}={v}" for k, v in overrides.items()] + [f"Outputs/file_base={OUT / name}"]
    subprocess.run([str(APP), "-i", str(HERE / "triaxial.i"), *args],
                   check=True, stdout=subprocess.DEVNULL)


def plot():
    fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(12, 5))
    pmax = 0
    for name, (label, _) in PATHS.items():
        d = pd.read_csv(OUT / f"{name}.csv").iloc[1:]  # skip t = 0 (stresses not yet computed)
        print(f"{name}: q_end = {d.q.iloc[-1] / 1e3:.2f} kPa, max |eps_v| = {d.eps_v.abs().max():.1e}")
        d = d.assign(p=d.p / 1e3, q=d.q / 1e3)  # kPa
        line, = ax1.plot(d.p, d.q, label=label)
        ax2.plot(100 * d.eps_axial, d.q, color=line.get_color(), label=label)
        y = d[d.f_j2 >= -1.0].head(1)  # first point on the yield surface (f in Pa)
        if not y.empty:
            ax1.plot(y.p, y.q, "o", color=line.get_color())
            ax2.plot(100 * y.eps_axial, y.q, "o", color=line.get_color())
        pmax = max(pmax, d.p.max())

    if MC_UNDRAINED.exists():  # MC, psi = 0: the undrained effective path is the p' = const path
        m = pd.read_csv(MC_UNDRAINED).iloc[1:]
        m = m.assign(p=m.p / 1e3, q=m.q / 1e3)
        ax1.plot(m.p, m.q, "k-", lw=2, alpha=0.4, label="MC (eff. stress), undrained effective path")
        ax2.plot(100 * m.eps_axial, m.q, "k-", lw=2, alpha=0.4, label="MC (eff. stress), p' = 100 kPa")
        # excess pore pressure at failure for the CTC at cell pressure 100 kPa: du = p - p'
        q_f = 2 * SU / 1e3
        ax1.annotate("", xy=(100 + q_f / 3, q_f), xytext=(100, q_f),
                     arrowprops=dict(arrowstyle="<->", color="grey"))
        ax1.text(100 + q_f / 6, q_f + 14, f"du = {q_f / 3:.0f} kPa", ha="center", fontsize=8)

    p = pd.Series([0, 1.1 * pmax])
    ax1.plot(p, 0 * p + 2 * SU / 1e3, "k--", lw=1, label=f"J2: q = +/- 2 su (su = {SU / 1e3:.1f} kPa)")
    ax1.plot(p, 0 * p - 2 * SU / 1e3, "k--", lw=1)
    ax1.plot(p, (6 * S * p * 1e3 + 6 * C * math.cos(PHI)) / (3 - S) / 1e3, "k:", lw=1,
             label="MC (sharp), compression / extension")
    ax1.plot(p, -(6 * S * p * 1e3 + 6 * C * math.cos(PHI)) / (3 + S) / 1e3, "k:", lw=1)
    ax1.set(xlabel="p, p' (kPa)", ylabel="q (kPa)",
            title="Undrained paths: J2 total (coloured), MC effective (grey)")
    ax1.axhline(0, color="grey", lw=0.5)
    ax1.legend(fontsize=7)
    ax2.set(xlabel="axial strain (%), compression > 0", ylabel="q (kPa)", title="q - axial strain")
    ax2.axhline(0, color="grey", lw=0.5)
    ax2.legend(fontsize=7)
    fig.tight_layout()
    fig.savefig(HERE / "triaxial_pq.png", dpi=150)
    print(f"wrote {HERE / 'triaxial_pq.png'}")


if __name__ == "__main__":
    if "--plot" not in sys.argv:
        for name, (_, overrides) in PATHS.items():
            print(f"running {name}")
            run(name, overrides)
    plot()
