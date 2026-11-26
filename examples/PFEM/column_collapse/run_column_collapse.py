"""
PFEM simulation of the collapse of a cohesive soil column on a frictionless base.
Half of the column is modeled, with a symmetry plane at x = 0.

At every step, the particles (mesh nodes) are triangulated by gmsh alpha shapes, Redback solves
one time step on that mesh, and the particles move to their displaced positions. The state of
the material is carried from one mesh to the next through CSV files (see scripts/pfem/transfer.py).

Run from this directory, in an environment where the gmsh alphashapes Python API is importable:
    python run_column_collapse.py
"""

import os
import sys
import time

import gmsh

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "..", "..", "scripts"))
import pfem  

# Redback executable, overridable with the REDBACK_EXECUTABLE environment variable
EXECUTABLE = os.environ.get(
    "REDBACK_EXECUTABLE", os.path.join(HERE, "..", "..", "..", "redback-opt")
)
MPI_PROCESSES = 1
THREADS = 1

# Soil column, sitting on y = 0 and centered on x = 0 (m); the model is its half x >= 0
WIDTH = 0.2
HEIGHT = 0.5
# Background box containing the column during the whole collapse (m)
BOX = (0.0, 1.0, 0.0, 1.0)

MESH_SIZE = 0.02
# 1.2 removes elements a little larger than the target size, which detaches the free surface
# without creating holes in the bulk
ALPHA = 1.2

DT = 0.005
N_STEPS = 60

# Quantities carried from one mesh to the next. Each one needs a <name>_fcn function in
# column_step.i, and must be sampled by the 'quadrature_points' or 'nodes' VectorPostprocessor.
STATE_VARIABLES = [
    "stress_xx", "stress_xy", "stress_yy", "stress_zz",
    "elastic_strain_xx", "elastic_strain_xy", "elastic_strain_yy", "elastic_strain_zz",
    "plastic_strain_xx", "plastic_strain_xy", "plastic_strain_yy", "plastic_strain_zz",
    "mc_int",
] 
KINEMATIC_VARIABLES = ["vel_x", "vel_y", "accel_x", "accel_y"]

# One Exodus file per step, with the final configuration of the step
OUTPUT = "output"
# Files of the current step only (mesh, samples, transfer files, log), overwritten at every step
WORK = "work"


def build_rectangle(x_min, x_max, y_min, y_max, size):
    """Rectangle in the current gmsh model; returns its curve tags, bottom first."""
    corners = [(x_min, y_min), (x_max, y_min), (x_max, y_max), (x_min, y_max)]
    points = [gmsh.model.geo.addPoint(x, y, 0, size) for x, y in corners]
    curves = [gmsh.model.geo.addLine(points[i], points[(i + 1) % 4]) for i in range(4)]
    gmsh.model.geo.addPlaneSurface([gmsh.model.geo.addCurveLoop(curves)])
    gmsh.model.geo.synchronize()
    return curves


def build_background():
    """Background box, with the boundary names used in the input files."""
    bottom, _, _, left = build_rectangle(*BOX, size=(BOX[1] - BOX[0]) / 10)
    gmsh.model.addPhysicalGroup(1, [bottom], name="bottom")
    gmsh.model.addPhysicalGroup(1, [left], name="symmetry")


def initial_particles():
    """Nodes of a regular mesh of the half column."""
    gmsh.model.add("column")
    build_rectangle(0, WIDTH / 2, 0, HEIGHT, MESH_SIZE)
    gmsh.model.mesh.generate(2)
    _, coords, _ = gmsh.model.mesh.getNodes()
    gmsh.model.remove()
    return coords.reshape(-1, 3)


def main():
    os.chdir(HERE)
    os.makedirs(OUTPUT, exist_ok=True)
    os.makedirs(WORK, exist_ok=True)
    gmsh.initialize()
    gmsh.option.setNumber("General.Terminal", 0)

    # Search margin for the projection of the boundary particles: 1 % of the smallest element
    # covers round-off in the positions, and is far below the particle spacing, so that a
    # particle cannot be projected onto a boundary it is not on
    mesh = pfem.AlphaShapeMesh(initial_particles(), build_background, ALPHA, MESH_SIZE, 0.01 * MESH_SIZE)
    transfer = {}
    mesh_file = f"{WORK}/pfem.msh"
    # Absolute, because MOOSE writes the target of the _FINAL links relative to the working
    # directory instead of the directory of the link
    samples = os.path.abspath(f"{WORK}/samples")
    state_file = f"{WORK}/state.csv"
    kinematics_file = f"{WORK}/kinematics.csv"
    log_file = f"{WORK}/moose.log"

    for step in range(N_STEPS + 1):
        start = time.time()
        tags, coords = mesh.remesh(mesh_file)

        overrides = {
            "Mesh/file": mesh_file,
            "Outputs/exodus/file_base": f"{OUTPUT}/step_{step:04d}",
            "Outputs/csv/file_base": samples,
        }
        if step == 0:
            input_file = "column_init.i"
        else:
            input_file = "column_step.i"
            overrides["Executioner/start_time"] = (step - 1) * DT
            overrides["Executioner/end_time"] = step * DT
            overrides["Executioner/dt"] = DT
            overrides.update(transfer)

        pfem.run_moose(EXECUTABLE, input_file, overrides, MPI_PROCESSES, THREADS, log_file)

        quadrature_points = pfem.last_sample(samples, "quadrature_points")
        nodes = pfem.last_sample(samples, "nodes")
        n_state, state_columns = pfem.write_property_file(state_file, quadrature_points, STATE_VARIABLES)
        n_nodes, kinematic_columns = pfem.write_property_file(kinematics_file, nodes, KINEMATIC_VARIABLES)
        transfer = pfem.property_file_overrides("state", state_file, n_state, state_columns)
        transfer.update(pfem.property_file_overrides("kinematics", kinematics_file, n_nodes, kinematic_columns))

        mesh.move_nodes(tags, pfem.nodal_displacements(coords, nodes))
        print(f"step {step:4d}: {len(tags):6d} particles, {n_state:6d} quadrature points, "
              f"{time.time() - start:6.1f} s", flush=True)

    gmsh.finalize()


if __name__ == "__main__":
    main()
