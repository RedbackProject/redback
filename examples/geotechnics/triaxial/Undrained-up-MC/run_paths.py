"""Run undrained coupled u-p (effective stress MC + pore water) triaxial paths with triaxial.i and
plot p'-q, q-eps_a and du-eps_a, together with the total stress J2 model (../Undrained-J2) and the
drained constant-p' path (../Perfect-Plasticity-MC) when their CSV files exist.

Each path is a set of command-line overrides of triaxial.i:
  p0_eff  initial isotropic effective stress p'0 (Pa)
  u0      initial pore pressure = back pressure (Pa); cell pressure = p'0 + u0
  K       d(sigma_r)/d(sigma_a) (total stresses): 0 = conventional triaxial
  eps_max final axial strain (< 0 compression, > 0 extension)
  psi     dilation angle (deg)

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
J2_CTC = HERE.parent / "Undrained-J2" / "out" / "ctc_100.csv"
DRAINED_PCONST = HERE.parent / "Perfect-Plasticity-MC" / "out" / "pconst_100.csv"

# name: (label, overrides)
PATHS = {
    "ctc_100": ("CTC, p'0 = 100 kPa, u0 = 0", dict(p0_eff=100e3, u0=0, K=0, eps_max=-0.05, n_steps=200)),
    "ctc_100_bp200": ("CTC, p'0 = 100 kPa, u0 = 200 kPa (back pressure)",
                      dict(p0_eff=100e3, u0=200e3, K=0, eps_max=-0.05, n_steps=200)),
    "te_100": ("TE, p'0 = 100 kPa, u0 = 0", dict(p0_eff=100e3, u0=0, K=0, eps_max=0.05, n_steps=200)),
    "ctc_100_psi5": ("CTC, p'0 = 100 kPa, psi = 5 deg (dilatant)",
                     dict(p0_eff=100e3, u0=0, K=0, eps_max=-0.05, n_steps=200, psi=5)),
}

# Mohr-Coulomb parameters of triaxial.i (for the reference failure lines)
C, PHI = 1e3, math.radians(30)


def run(name, overrides):
    OUT.mkdir(exist_ok=True)
    args = [f"{k}={v}" for k, v in overrides.items()] + [f"Outputs/file_base={OUT / name}"]
    subprocess.run([str(APP), "-i", str(HERE / "triaxial.i"), *args],
                   check=True, stdout=subprocess.DEVNULL)


def load(path):
    return pd.read_csv(path).iloc[1:]  # skip t = 0 (stresses not yet computed)


def q_mc(p_eff, sign):
    """Sharp Mohr-Coulomb in p'-q: compression (sign = +1) and extension (sign = -1)."""
    s = math.sin(PHI)
    return sign * 6 * (C * math.cos(PHI) + p_eff * s) / (3 - sign * s)


def plot():
    fig, (ax1, ax2, ax3) = plt.subplots(1, 3, figsize=(18, 5.5))
    for name, (label, _) in PATHS.items():
        d = load(OUT / f"{name}.csv")
        d = d.assign(**{c: d[c] / 1e3 for c in ("p_eff", "p", "q", "du")})  # kPa
        style = dict(ls="none", marker="x", ms=4, markevery=8) if "bp200" in name else dict()
        line, = ax1.plot(d.p_eff, d.q, label=label, **style)
        col = line.get_color()
        if name in ("ctc_100", "te_100"):  # total path: horizontal gap to the effective path = du
            ax1.plot(d.p, d.q, "--", color=col, lw=1, label=f"{label.split(',')[0]}: total path")
        ax2.plot(100 * d.eps_axial, d.q, color=col, label=label, **style)
        ax3.plot(100 * d.eps_axial, d.du, color=col, label=label, **style)

    if J2_CTC.exists():
        j = load(J2_CTC)
        ax1.plot(j.p / 1e3, j.q / 1e3, "-", color="grey", lw=3, alpha=0.4,
                 label="Undrained-J2 CTC (total stress), cell 100 kPa")
        ax2.plot(100 * j.eps_axial, j.q / 1e3, "-", color="grey", lw=3, alpha=0.4, label="Undrained-J2 CTC")
    if DRAINED_PCONST.exists():
        m = load(DRAINED_PCONST)
        ax1.plot(m.p / 1e3, m.q / 1e3, "k-", lw=1, alpha=0.6, label="drained MC, p constant (pconst_100)")
        ax2.plot(100 * m.eps_axial, m.q / 1e3, "k-", lw=1, alpha=0.6, label="drained MC, p constant")

    pp = [x * 2.5e3 for x in range(81)]  # 0-200 kPa
    ax1.plot([x / 1e3 for x in pp], [q_mc(x, 1) / 1e3 for x in pp], "k--", lw=1,
             label="MC (sharp), compression / extension")
    ax1.plot([x / 1e3 for x in pp], [q_mc(x, -1) / 1e3 for x in pp], "k--", lw=1)

    ax1.set(xlabel="p', p (kPa)", ylabel="q (kPa)", xlim=(0, 200), ylim=(-110, 300),
            title="Effective paths (solid), total paths (dashed)")
    ax2.set(xlabel="axial strain (%), compression > 0", ylabel="q (kPa)", title="q - axial strain")
    ax3.set(xlabel="axial strain (%), compression > 0", ylabel="excess pore pressure du (kPa)",
            title="du - axial strain")
    for ax in (ax1, ax2, ax3):
        ax.axhline(0, color="grey", lw=0.5)
        ax.legend(fontsize=7)
    fig.tight_layout()
    fig.savefig(HERE / "triaxial_pq.png", dpi=150)
    print(f"wrote {HERE / 'triaxial_pq.png'}")


if __name__ == "__main__":
    if "--plot" not in sys.argv:
        for name, (_, overrides) in PATHS.items():
            print(f"running {name}")
            run(name, overrides)
    plot()
