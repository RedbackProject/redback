"""
PFEM simulation of the deep penetration of a rigid strip footing into an overconsolidated clay
(Modified Cam Clay) under gravity, in plane strain. Half of the footing is modeled (x >= 0).

The footing is not meshed: it is a slot in the background model, from the symmetry axis to its
half-width, and the background is rebuilt at every step at the new depth of the footing base.
At every step, the particles (mesh nodes) are triangulated by gmsh alpha shapes, Redback solves
one quasi-static step in which the footing moves down by INCREMENT, and the particles move to
their displaced positions. The state of the clay is carried from one mesh to the next through a
CSV file (see scripts/pfem/transfer.py).

The clay is overconsolidated by the erosion of EROSION meters of the same clay: its
preconsolidation pressure is that of a normally consolidated clay under the former overburden,
so that the overconsolidation ratio decreases from infinity at the surface with depth.

Run from this directory, in an environment where the gmsh alphashapes Python API is importable:
    python run_strip_footing.py
"""

import os
import sys
import time

import gmsh
import numpy as np
import pandas as pd

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "..", "..", "scripts"))
import pfem  

# Redback executable, overridable with the REDBACK_EXECUTABLE environment variable
EXECUTABLE = os.environ.get(
    "REDBACK_EXECUTABLE", os.path.join(HERE, "..", "..", "..", "redback-opt")
)
MPI_PROCESSES = 1
THREADS = 1

# Geometry (m): footing of width 0.4 m
HALF_WIDTH = 0.2
SOIL_WIDTH = 2.0
SOIL_HEIGHT = 2.5
# Initial depth of the footing base, one element, so that clay lies against the footing side,
# whose boundary condition needs a nonempty sideset
EMBEDMENT = 0.02
# Top of the background model, above the soil surface so that the clay can heave
TOP = 3.0

# Clay. The driver needs these for the initial state and passes them to MOOSE
DENSITY = 1800  # kg/m3
GRAVITY = 9.81
CSL = 1.0  # slope M of the critical state line
LAMBDA_STAR = 0.1  # modified compression index
KAPPA_STAR = 0.02  # modified swelling index
EROSION = 2.0  # m of clay eroded since the clay was normally consolidated
# Reference of the hardening law pc = -PC_REF exp(-rate eps_vp), in Pa: the initial plastic
# volumetric strain eps_vp sets the initial preconsolidation pressure
PC_REF = 100e3

# Penetration per step and number of steps: 0.4 m in total, i.e. the footing width. MOOSE takes
# two time steps per PFEM step (footing_step.i), i.e. 2.5 mm, an eighth of the element size under
# the footing
INCREMENT = 0.005
N_STEPS = 80

# Target mesh size: H_MIN over the path of the footing, from the surface to its final depth,
# growing with the distance to that path up to H_MAX. The fine zone is fixed because the alpha
# shape only refines elements that it keeps, i.e. not around a tool moving into coarser particles.
H_MIN = 0.02
H_MAX = 0.15
GRADING = 0.25
ALPHA = 1.5

# Quantities carried from one mesh to the next. Each one needs a <name>_fcn function in
# footing_step.i, and must be sampled by the 'quadrature_points' VectorPostprocessor.
STATE_VARIABLES = [
    "stress_xx", "stress_xy", "stress_yy", "stress_zz",
    "plastic_strain_xx", "plastic_strain_xy", "plastic_strain_yy", "plastic_strain_zz",
    "eps_vp",
]  # fmt: skip

# One Exodus file per step, with the final configuration of the step, and the footing force
OUTPUT = "output"
# Files of the current step only (mesh, samples, transfer file, log), overwritten at every step
WORK = "work"


def mesh_size():
    """Target mesh size as a gmsh MathEval expression, refined over the path of the footing."""
    final_base = SOIL_HEIGHT - EMBEDMENT - N_STEPS * INCREMENT
    distance = f"Sqrt(Max(0, x - {HALF_WIDTH})^2 + Max(0, {final_base} - y)^2)"
    return f"Min({H_MAX}, {H_MIN} + {GRADING}*{distance})"


def build_polygon(corners):
    """Closed polygon in the current gmsh model; returns its curve tags, in order."""
    points = [gmsh.model.geo.addPoint(x, y, 0) for x, y in corners]
    curves = [gmsh.model.geo.addLine(points[i], points[(i + 1) % len(points)]) for i in range(len(points))]
    gmsh.model.geo.addPlaneSurface([gmsh.model.geo.addCurveLoop(curves)])
    gmsh.model.geo.synchronize()
    return curves


def clay_outline(base, top):
    """Outline of a domain from the symmetry axis to SOIL_WIDTH, up to top, minus the footing."""
    return [(0, 0), (SOIL_WIDTH, 0), (SOIL_WIDTH, top), (HALF_WIDTH, top), (HALF_WIDTH, base), (0, base)]


def build_background(base):
    """Container of the clay with the footing cut out, base at height base, named boundaries."""
    bottom, right, _, side, footing_base, symmetry = build_polygon(clay_outline(base, TOP))
    names = {bottom: "bottom", right: "right", side: "footing_side", footing_base: "footing_base",
             symmetry: "symmetry"}  # fmt: skip
    for curve, name in names.items():
        gmsh.model.addPhysicalGroup(1, [curve], name=name)


def initial_particles(base):
    """Nodes of a mesh of the clay around the embedded footing, graded as the PFEM meshes."""
    gmsh.model.add("clay")
    build_polygon(clay_outline(base, SOIL_HEIGHT))
    field = gmsh.model.mesh.field.add("MathEval")
    gmsh.model.mesh.field.setString(field, "F", mesh_size())
    gmsh.model.mesh.field.setAsBackgroundMesh(field)
    gmsh.option.setNumber("Mesh.MeshSizeFromPoints", 0)
    gmsh.option.setNumber("Mesh.MeshSizeExtendFromBoundary", 0)
    gmsh.model.mesh.generate(2)
    _, coords, _ = gmsh.model.mesh.getNodes()
    gmsh.model.remove()
    return coords.reshape(-1, 3)


def initial_state(coords):
    """
    Initial state at the particles. The clay was normally consolidated under K0 conditions by
    the vertical stress sigma_v,max = rho g (depth + EROSION), with Jaky's K0nc = 1 - sin(phi),
    which sets the preconsolidation pressure: the Modified Cam Clay ellipse through the stress
    at sigma_v,max. The current horizontal and out-of-plane stresses are K0 times the vertical
    stress, with K0 = K0nc OCR^sin(phi) (Mayne and Kulhawy, 1982) capped at 1, which keeps the
    stress inside the yield surface near the surface, where the vertical OCR tends to infinity.
    Stresses are negative in compression.
    """
    sin_phi = 3 * CSL / (6 + CSL)  # friction angle of the critical state line in compression
    k0_nc = 1 - sin_phi
    depth = SOIL_HEIGHT - coords[:, 1]
    sigma_v = DENSITY * GRAVITY * depth
    sigma_v_max = DENSITY * GRAVITY * (depth + EROSION)
    p_max = (1 + 2 * k0_nc) / 3 * sigma_v_max
    q_max = (1 - k0_nc) * sigma_v_max
    pc = p_max + q_max**2 / (CSL**2 * p_max)
    ocr = sigma_v_max / np.maximum(sigma_v, 1e-12)
    k0 = np.minimum(k0_nc * ocr**sin_phi, 1.0)
    rate = 1 / (LAMBDA_STAR - KAPPA_STAR)
    return pd.DataFrame({"x": coords[:, 0], "y": coords[:, 1], "disp_x": 0.0, "disp_y": 0.0,
                         "stress_xx": -k0 * sigma_v, "stress_yy": -sigma_v, "stress_zz": -k0 * sigma_v,
                         "eps_vp": -np.log(pc / PC_REF) / rate})  # fmt: skip


def main():
    os.chdir(HERE)
    os.makedirs(OUTPUT, exist_ok=True)
    os.makedirs(WORK, exist_ok=True)
    gmsh.initialize()
    gmsh.option.setNumber("General.Terminal", 0)

    base = SOIL_HEIGHT - EMBEDMENT
    particles = initial_particles(base)
    # Search margin for the projection of the boundary particles: 1 % of the smallest element
    # covers round-off in the positions, and is far below the particle spacing, so that a
    # particle cannot be projected onto a boundary it is not on
    mesh = pfem.AlphaShapeMesh(particles, lambda: build_background(base), ALPHA, mesh_size(), 0.01 * H_MIN)
    mesh_file = f"{WORK}/pfem.msh"
    # Absolute, because MOOSE writes the target of the _FINAL links relative to the working
    # directory instead of the directory of the link
    samples = os.path.abspath(f"{WORK}/samples")
    state_file = f"{WORK}/state.csv"
    log_file = f"{WORK}/moose.log"

    transfer = pfem.property_file_overrides(
        "state", state_file, *pfem.write_property_file(state_file, initial_state(particles), STATE_VARIABLES)
    )
    footing_force = []

    # Step -1 holds the footing still and brings the initial state, mapped from the particles, to
    # equilibrium on the PFEM mesh, so that the first loaded step starts from equilibrium
    for step in range(-1, N_STEPS):
        start = time.time()
        tags, coords = mesh.remesh(mesh_file)
        increment = INCREMENT if step >= 0 else 0.0

        overrides = {
            "Mesh/file": mesh_file,
            "Outputs/exodus/file_base": f"{OUTPUT}/step_{step:04d}" if step >= 0 else f"{OUTPUT}/initial",
            "Outputs/csv/file_base": samples,
            # Step n runs from time n + 1 to n + 2: MOOSE skips the final output of a run ending
            # at time 0
            "BCs/footing_y/function": f"{-increment}*(t - {step + 1})",
            "Executioner/start_time": step + 1,
            "Executioner/end_time": step + 2,
            "Materials/density/prop_values": DENSITY,
            "UserObjects/mcc/CSL": CSL,
            "UserObjects/pc_law/value_0": -PC_REF,
            "UserObjects/pc_law/rate": 1 / (LAMBDA_STAR - KAPPA_STAR),
            "Materials/elasticity/kappa_star": KAPPA_STAR,
        }
        overrides.update(transfer)
        pfem.run_moose(EXECUTABLE, "footing_step.i", overrides, MPI_PROCESSES, THREADS, log_file)

        quadrature_points = pfem.last_sample(samples, "quadrature_points")
        nodes = pfem.last_sample(samples, "nodes")
        n_state, state_columns = pfem.write_property_file(state_file, quadrature_points, STATE_VARIABLES)
        transfer = pfem.property_file_overrides("state", state_file, n_state, state_columns)

        # Move the footing, then the particles against its new position
        base -= increment
        mesh.set_background(lambda: build_background(base))
        mesh.move_nodes(tags, pfem.nodal_displacements(coords, nodes))

        penetration = (step + 1) * INCREMENT
        # Force on the half footing, per unit length (N/m)
        force = pd.read_csv(f"{samples}.csv")["footing_force"].iloc[-1]
        footing_force.append((penetration, force))
        pd.DataFrame(footing_force, columns=["penetration", "footing_force"]).to_csv(
            f"{OUTPUT}/footing_force.csv", index=False
        )
        print(f"step {step:4d}: {len(tags):6d} particles, {n_state:6d} quadrature points, "
              f"penetration {penetration:.3f} m, mean pressure {force / HALF_WIDTH / 1e3:8.1f} kPa, "
              f"{time.time() - start:6.1f} s", flush=True)

    gmsh.finalize()


if __name__ == "__main__":
    main()
