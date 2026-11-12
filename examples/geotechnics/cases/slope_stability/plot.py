"""Results of the shear strength reduction of test_slope_m.i.

Top: crest displacement against the strength reduction factor F, with the factor of safety of
Bishop's simplified method. Bottom: displacement accumulated during the strength reduction at the
last converged step, with Bishop's critical circle.
"""
import matplotlib.pyplot as plt
import numpy as np
from matplotlib.tri import Triangulation
from scipy.io import netcdf_file

# Output of bishop.py: factor of safety, centre (m) and radius (m) of the critical circle
FS_BISHOP = 1.948
XC, YC, RADIUS = 18.26, 30.58, 20.85

data = np.genfromtxt("test_slope_m_out.csv", delimiter=",", names=True)[1:]  # skip t = 0
crest = np.hypot(data["crest_disp_x"], data["crest_disp_y"])

exo = netcdf_file("test_slope_m_out.e", "r", mmap=False)
x, y = exo.variables["coordx"][:], exo.variables["coordy"][:]
triangles = exo.variables["connect1"][:] - 1
# nodal variables are written in the order disp_x, disp_y; step 0 is t = 0 and step 1 the
# gravity loading
ux, uy = exo.variables["vals_nod_var1"][:], exo.variables["vals_nod_var2"][:]
du = np.hypot(ux[-1] - ux[1], uy[-1] - uy[1])

fig, (ax1, ax2) = plt.subplots(2, 1, figsize=(7, 8))

ax1.plot(data["srf"], crest * 1e3, "-o", ms=3, label="Redback")
ax1.axvline(FS_BISHOP, color="k", ls="--", label=f"Bishop, F = {FS_BISHOP}")
ax1.set_xlabel("Strength reduction factor F (-)")
ax1.set_ylabel("Crest displacement (mm)")
ax1.grid(alpha=0.3)
ax1.legend()

contours = ax2.tricontourf(Triangulation(x, y, triangles), du * 1e3, levels=20, cmap="viridis")
fig.colorbar(contours, ax=ax2, label="Displacement (mm)", shrink=0.8)
theta = np.linspace(-np.pi, 0, 400)
xs, ys = XC + RADIUS * np.cos(theta), YC + RADIUS * np.sin(theta)
ground = np.interp(xs, [15, 32.321], [10, 20])
below = ys <= ground
ax2.plot(xs[below], ys[below], "w--", label="Bishop critical circle")
ax2.set_aspect("equal")
ax2.set_xlabel("x (m)")
ax2.set_ylabel("y (m)")
ax2.set_title(f"F = {data['srf'][-1]:.3f}")
ax2.legend(loc="lower right")

fig.tight_layout()
fig.savefig("slope_stability.png", dpi=150)
plt.show()
