"""Reference factor of safety of the slope by Bishop's simplified method of slices.

Circular slip surfaces are searched over the centre (xc, yc) and the radius R. The geometry and
the soil are those of test_slope_m.i; the slope slides towards -x.
"""
import numpy as np
from scipy.optimize import minimize

C = 20e3  # cohesion (Pa)
TAN_PHI = np.tan(np.radians(25))
GAMMA = 1937 * 9.81  # unit weight (N/m3)
X_TOE, X_CREST, Y_FOOT, Y_TOP = 15.0, 32.321, 10.0, 20.0
WIDTH = 47.321
N_SLICES = 400


def ground(x):
    """Elevation of the ground surface (m)."""
    return np.interp(x, [X_TOE, X_CREST], [Y_FOOT, Y_TOP])


def factor_of_safety(circle):
    xc, yc, radius = circle
    # slice centres over the horizontal extent of the circle inside the model
    edges = np.linspace(max(xc - radius, 0.0), min(xc + radius, WIDTH), N_SLICES + 1)
    x = 0.5 * (edges[1:] + edges[:-1])
    width = edges[1] - edges[0]
    base = yc - np.sqrt(radius**2 - (x - xc) ** 2)
    height = ground(x) - base
    inside = height > 0
    # reject circles that cut the rigid base or the lateral boundaries of the model
    if inside.sum() < 10 or base[inside].min() < 0 or yc < Y_TOP or inside[0] or inside[-1]:
        return np.inf
    x, height = x[inside], height[inside]
    weight = GAMMA * height * width
    sin_a = (x - xc) / radius
    cos_a = np.sqrt(1 - sin_a**2)
    driving = np.sum(weight * sin_a)
    if driving <= 0:
        return np.inf
    fs = 1.0
    for _ in range(100):  # fixed point iteration on the implicit Bishop equation
        m_alpha = cos_a + sin_a * TAN_PHI / fs
        fs_new = np.sum((C * width + weight * TAN_PHI) / m_alpha) / driving
        if abs(fs_new - fs) < 1e-8:
            break
        fs = fs_new
    return fs_new


best = None
for xc in np.linspace(5, 30, 26):
    for yc in np.linspace(21, 50, 30):
        for radius in np.linspace(8, 50, 43):
            fs = factor_of_safety((xc, yc, radius))
            if best is None or fs < best[0]:
                best = (fs, xc, yc, radius)

res = minimize(factor_of_safety, best[1:], method="Nelder-Mead", options={"xatol": 1e-4, "fatol": 1e-6})
print(f"Bishop factor of safety: {res.fun:.3f}")
print(f"critical circle: centre ({res.x[0]:.2f}, {res.x[1]:.2f}) m, radius {res.x[2]:.2f} m")
