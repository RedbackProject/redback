"""Results of the Modified Cam Clay examples against the predictions of the model: isotropic
compression (isotropic.i) and drained triaxial tests (triaxial.i, run.py).
"""
import matplotlib.pyplot as plt
import numpy as np
import pandas as pd

# Parameters of the inputs (kPa)
PC0 = 200.0
M = 1.0
LAMBDA_STAR = 0.1
KAPPA_STAR = 0.02
OCRS = (1, 1.5, 2, 5)


def critical_state(p0):
    """Intersection of the drained stress path dq = 3 dp from (p0, 0) with q = M p."""
    p = 3 * p0 / (3 - M)
    return p, M * p


def ellipse(pc):
    p = np.linspace(0, pc, 200)
    return p, M * np.sqrt(p * (pc - p))


fig, axes = plt.subplots(1, 3, figsize=(15, 4.5))
p_csl = np.array([0, 320])
axes[0].plot(p_csl, M * p_csl, "k-", lw=1, label="Critical state line")
axes[0].plot(*ellipse(PC0), "k--", lw=1, label="Initial yield surface")
# dense side (dilation, softening) above the critical state line, loose side (compaction,
# hardening) below
axes[0].fill_between(p_csl, M * p_csl, 320, color="0.9", zorder=0)
box = dict(facecolor="white", alpha=0.7, edgecolor="none")
axes[0].text(70, 165, "dense side:\ndilation,\nsoftening", ha="center", fontsize=8, bbox=box)
axes[0].text(280, 100, "loose side:\ncompaction,\nhardening", ha="center", fontsize=8, bbox=box)

for ocr, color in zip(OCRS, ("C0", "C1", "C2", "C3")):
    p0 = PC0 / ocr
    data = pd.read_csv(f"drained_ocr{ocr}.csv").query("time > 0")
    # initial state: the postprocessors are not evaluated at t = 0
    data = pd.concat([pd.DataFrame({"eps_a": [0], "eps_v": [0], "p": [p0], "pc": [PC0], "q": [0]}), data])
    p_cs, q_cs = critical_state(p0)

    axes[0].plot(data.p, data.q, color=color, label=f"OCR = {ocr}")
    axes[0].plot(*ellipse(data.pc.iloc[-1]), color=color, ls=":", lw=1)
    axes[0].plot(p_cs, q_cs, "o", color=color, mfc="none")
    axes[1].plot(data.eps_a, data.q, color=color)
    axes[1].axhline(q_cs, color=color, ls=":", lw=1)
    axes[2].plot(data.eps_a, data.eps_v, color=color)

axes[0].plot([], [], "ko", mfc="none", label="Predicted critical state")
axes[0].plot([], [], "k:", lw=1, label="Final yield surface")
axes[0].set_xlabel("Effective mean pressure p' [kPa]")
axes[0].set_ylabel("Deviatoric stress q [kPa]")
axes[0].set_aspect("equal")
axes[0].set_xlim(0, 320)
axes[0].set_ylim(0, 320)
axes[0].legend(fontsize=7, loc="upper left")
axes[1].set_xlabel("Axial strain [%]")
axes[1].set_ylabel("Deviatoric stress q [kPa]")
axes[2].set_xlabel("Axial strain [%]")
axes[2].set_ylabel("Volumetric strain (compaction > 0) [%]")
fig.tight_layout()
fig.savefig("mcc_drained.png", dpi=150)

# Isotropic compression: swelling lines of slope kappa* and normal compression line of slope
# lambda* through the pressures of isotropic.i
data = pd.read_csv("isotropic_out.csv").query("time > 0")
data = pd.concat([pd.DataFrame({"p": [50.0], "eps_v": [0.0]}), data])
p_path = np.array([50, PC0, 400, 100, 400, 800])
slopes = np.array([KAPPA_STAR, LAMBDA_STAR, KAPPA_STAR, KAPPA_STAR, LAMBDA_STAR])
eps_path = np.concatenate([[0], np.cumsum(slopes * np.log(p_path[1:] / p_path[:-1]))])
fig, ax = plt.subplots(figsize=(6, 4.5))
ax.semilogx(data.p, data.eps_v, label="Redback")
ax.semilogx(p_path, 100 * eps_path, "ko", mfc="none", label="Predicted")
ax.set_xticks([50, 100, 200, 400, 800], labels=["50", "100", "200", "400", "800"])
ax.minorticks_off()
ax.invert_yaxis()
ax.set_xlabel("Effective mean pressure p' [kPa]")
ax.set_ylabel("Volumetric strain (compaction > 0) [%]")
ax.grid(alpha=0.3)
ax.legend()
fig.tight_layout()
fig.savefig("mcc_isotropic.png", dpi=150)

plt.show()
