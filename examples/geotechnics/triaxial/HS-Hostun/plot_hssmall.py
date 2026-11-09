import os

import matplotlib.pyplot as plt
import pandas as pd

ref = pd.read_csv("reference.csv")
fig, axes = plt.subplots(2, 2, figsize=(10, 8))

for row, (sand, figure) in enumerate((("loose", "17-17"), ("dense", "17-18"))):
    for sigma3, color in ((100, "C0"), (300, "C1"), (600, "C2")):
        file = f"triaxial_hssmall_{sand}_{sigma3}.csv"
        if not os.path.exists(file):
            continue
        data = pd.read_csv(file).query("time > 0")
        r = ref[(ref.figure == figure) & (ref.sigma3_kPa == sigma3)]

        ax = axes[row, 0]
        for series, marker in (("experiment", "+"), ("plaxis_HSsmall", "o")):
            s = r[(r.series == series) & (r.y_name == "sigma1_over_sigma3")]
            ax.plot(s.x.astype(float) * 100, s.y, marker, color=color, mfc="none")
        ax.plot(data.minus_eps1, data.stress_ratio, color=color, label=f"{sigma3} kPa")

        ax = axes[row, 1]
        for series, marker in (("experiment", "+"), ("plaxis_HSsmall", "o")):
            s = r[(r.series == series) & (r.y_name == "G_secant")]
            ax.plot(s.x.astype(float), s.y / 1e3, marker, color=color, mfc="none")
        data = data[data.eps1_minus_eps3 > 1e-6]
        ax.plot(data.eps1_minus_eps3, data.G_secant, color=color)

    axes[row, 0].set_xlim(0, 10)
    axes[row, 0].set_xlabel("Axial Strain [%]")
    axes[row, 0].set_ylabel("Stress Ratio $\\sigma_1/\\sigma_3$ [-]")
    axes[row, 0].set_title(f"{sand.capitalize()} Hostun sand")
    axes[row, 1].set_xscale("log")
    axes[row, 1].set_xlim(1e-5, 1e-1)
    axes[row, 1].set_xlabel("$\\varepsilon_1 - \\varepsilon_3$ [-]")
    axes[row, 1].set_ylabel("Secant Shear Modulus [MPa]")
    axes[row, 1].set_title(f"{sand.capitalize()} Hostun sand")

axes[0, 0].plot([], [], "k+", label="Test")
axes[0, 0].plot([], [], "ko", mfc="none", label="PLAXIS HSsmall")
axes[0, 0].plot([], [], "k", label="Redback HSsmall")
axes[0, 0].legend()
fig.tight_layout()
fig.savefig("triaxial_hssmall.png", dpi=150)
plt.show()
