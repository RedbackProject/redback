import matplotlib.pyplot as plt
import pandas as pd

# The strain axis of Figure 17-19 is ambiguous: reading its '3e-4' label as exact scales the
# digitised strains by 1.2, which matches the elastic unloading branch of the test better.
X_SCALE = 1.2

ref = pd.read_csv("reference.csv").query("figure == '17-19'")
data = pd.read_csv("cyclic_out.csv").query("time >= 0")

for series, marker in (("test_initial", "o"), ("test_reloading", "s")):
    test = ref[ref.series == series]
    plt.plot(X_SCALE * test.x * 1e4, test.y, marker, color="0.6", mfc="none", lw=0.8, ls="-",
             label="Test" if series == "test_initial" else None)
plaxis = ref[ref.series.isin(["plaxis_HSsmall_unloading", "plaxis_HSsmall_reloading"])]
plt.plot(X_SCALE * plaxis.x * 1e4, plaxis.y, "k", lw=1, label="PLAXIS HSsmall")
plt.plot(data.eps1 * 1e4, data.q, label="Redback HSsmall")

plt.xlabel("Axial Strain [1e-4]")
plt.ylabel("Deviatoric Stress [kPa]")
plt.title("Dense Hostun sand, $\\sigma_3$ = 300 kPa")
plt.legend()
plt.tight_layout()
plt.savefig("cyclic.png", dpi=150)
plt.show()
