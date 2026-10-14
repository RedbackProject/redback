"""Load-settlement curve of the rigid footing: residual-based (tag 'ref') and
SidesetReaction forces from model_out.csv, against the PLAXIS reference (588 kN).
"""
from pathlib import Path

import matplotlib.pyplot as plt
import numpy as np

data = np.genfromtxt("model_out.csv", delimiter=",", names=True)

settlement = -data["settlement"] * 1e3  # mm, positive downwards
f_ref = -data["footing_force"] / 1e3  # kN, compression positive
f_sideset = -data["footing_force_sideset"] / 1e3

plt.plot(settlement, f_ref, "-o", ms=3, label="MOOSE, residual (tag 'ref')")
plt.plot(settlement, f_sideset, "--s", ms=3, label="MOOSE, SidesetReaction")
plt.plot(50, 588, "k*", ms=12, label="PLAXIS, 588 kN at 50 mm")
plt.xlabel("Footing settlement (mm)")
plt.ylabel("Total footing force (kN)")
plt.grid(alpha=0.3)
plt.legend()
plt.tight_layout()
plt.savefig("load_displacement.png", dpi=150)
plt.show()
