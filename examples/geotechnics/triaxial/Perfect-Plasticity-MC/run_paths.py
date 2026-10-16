"""Run drained triaxial stress paths with triaxial.i and plot them in the p-q plane.

Each path is a set of command-line overrides of triaxial.i:
  p0      initial isotropic stress (Pa)
  K       d(sigma_r)/d(sigma_a): 0 = conventional triaxial, -0.5 = constant p
  eps_max final axial strain (< 0 compression, > 0 extension)
The first point with f_mc >= 0 (stress on the yield surface) is marked on the plot.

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

# name: (label, overrides)
PATHS = {
    "ctc_50": ("CTC, p0 = 50 kPa", dict(p0=50e3, K=0, eps_max=-0.05, n_steps=200)),
    "ctc_100": ("CTC, p0 = 100 kPa", dict(p0=100e3, K=0, eps_max=-0.05, n_steps=200)),
    "ctc_200": ("CTC, p0 = 200 kPa", dict(p0=200e3, K=0, eps_max=-0.05, n_steps=200)),
    "pconst_100": ("p constant, p0 = 100 kPa", dict(p0=100e3, K=-0.5, eps_max=-0.05, n_steps=1000)),
    "te_100": ("extension (TE), p0 = 100 kPa", dict(p0=100e3, K=0, eps_max=0.05, n_steps=200)),
}

# Mohr-Coulomb parameters of triaxial.i (for the analytical failure lines)
C, PHI = 1e3, math.radians(30)


def run(name, overrides):
    OUT.mkdir(exist_ok=True)
    
    args = [f"{k}={v}" for k, v in overrides.items()] + [f"Outputs/file_base={OUT / name}"]
    subprocess.run([str(APP), "-i", str(HERE / "triaxial.i"), *args],
                   check=True)


def mc_lines(p):
    """Sharp Mohr-Coulomb in p-q: triaxial compression (q > 0) and extension (q < 0)."""
    s = math.sin(PHI)
    qc = 6 * s / (3 - s) * p + 6 * C * math.cos(PHI) / (3 - s)
    qe = -(6 * s / (3 + s) * p + 6 * C * math.cos(PHI) / (3 + s))
    return qc, qe


def plot():
    fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(12, 5))
    pmax = 0
    for name, (label, _) in PATHS.items():
        d = pd.read_csv(OUT / f"{name}.csv").iloc[1:]  # skip t = 0 (stresses not yet computed)
        d = d.assign(p=d.p / 1e3, q=d.q / 1e3)  # kPa
        line, = ax1.plot(d.p, d.q, label=label)
        ax2.plot(100 * d.eps_axial, d.q, color=line.get_color(), label=label)
        y = d[d.f_mc >= -1.0].head(1)  # first point on the yield surface (f in Pa)
        if not y.empty:
            ax1.plot(y.p, y.q, "o", color=line.get_color())
            ax2.plot(100 * y.eps_axial, y.q, "o", color=line.get_color())
        pmax = max(pmax, d.p.max())

    p = pd.Series([0, 1.1 * pmax])
    qc, qe = mc_lines(p * 1e3)
    ax1.plot(p, qc / 1e3, "k--", lw=1, label="MC (sharp), compression")
    ax1.plot(p, qe / 1e3, "k:", lw=1, label="MC (sharp), extension")
    ax1.set(xlabel="p' (kPa)", ylabel="q (kPa)", title="Stress paths (o = first yield)")
    ax1.axhline(0, color="grey", lw=0.5)
    ax1.legend(fontsize=8)
    ax2.set(xlabel="axial strain (%), compression > 0", ylabel="q (kPa)", title="q - axial strain")
    ax2.axhline(0, color="grey", lw=0.5)
    fig.tight_layout()
    fig.savefig(HERE / "triaxial_pq.png", dpi=150)
    print(f"wrote {HERE / 'triaxial_pq.png'}")


if __name__ == "__main__":
    if "--plot" not in sys.argv:
        for name, (_, overrides) in PATHS.items():
            print(f"running {name}")
            run(name, overrides)
    plot()
