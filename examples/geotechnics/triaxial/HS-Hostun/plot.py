import matplotlib.pyplot as plt
import pandas as pd

ref = pd.read_csv("reference.csv")

for sand, figures in (("loose", ("17-7", "17-8")), ("dense", ("17-9", "17-10"))):
    data = pd.read_csv(f"triaxial_{sand}_out.csv").query("time > 0")
    fig, axes = plt.subplots(1, 2, figsize=(10, 4))

    for ax, figure, y, ylabel in zip(axes, figures, ("q_abs", "eps_v"),
                                     ("Deviatoric Stress [kPa]", "Volumetric Strain [%]")):
        tests = ref[(ref.figure == figure) & ref.series.str.startswith("test")]
        for i, (_, test) in enumerate(tests.groupby("series")):
            ax.plot(test.x, test.y, color="0.6", lw=0.8, label="Tests (Desrues)" if i == 0 else None)
        plaxis = ref[(ref.figure == figure) & (ref.series == "plaxis_HS")]
        ax.plot(plaxis.x, plaxis.y, "ko", mfc="none", label="PLAXIS HS")
        ax.plot(data.minus_eps1, data[y], label="Redback HS")
        ax.set_xlabel("Axial Strain [%]")
        ax.set_ylabel(ylabel)

    axes[0].legend()
    fig.suptitle(f"{sand.capitalize()} Hostun sand, $\\sigma_3$ = 300 kPa")
    fig.tight_layout()
    fig.savefig(f"triaxial_{sand}.png", dpi=150)
    plt.show()

