# Collapse of a soil column with PFEM

A column of cohesive soil stands on a frictionless base. Its strength is suddenly lowered and it
collapses under its own weight: the soil spreads over the base until it stops. The
[Particle Finite Element Method](pfem/index.md) follows the large displacements of the soil that
a fixed mesh could not. This page explains how the method is implemented with Redback and
MOOSE, on this example. The inputs and the driver are in `examples/PFEM/column_collapse/`.

## Model

Half of the column is modeled, with a symmetry plane at $x = 0$, in plane strain. The column is
0.2 m wide and 0.5 m high. The background box in which the soil can move is 1 m x 1 m.

!table id=tab:column_parameters caption=Parameters of the soil column.
| Parameter | Value | Unit |
| :- | -: | :- |
| Young's modulus $E$ | 1 | MPa |
| Poisson's ratio $\nu$ | 0.4 | – |
| Density $\rho$ | 1800 | kg/m³ |
| Cohesion $c$, initial step | 50 | kPa |
| Cohesion $c$, dynamic steps | 1.5 | kPa |
| Friction and dilation angles | 0 | ° |
| Particle spacing $h$ | 0.02 | m |
| Alpha shape parameter $\alpha$ | 1.2 | – |
| Time step $\Delta t$ | 0.005 | s |
| Number of dynamic steps | 60 | – |

The soil is elastic and perfectly plastic, with the Mohr-Coulomb yield function of
`ComputeMultiPlasticityStress`. With a zero friction angle its strength is the cohesion only.
The base is frictionless and the particles can slide on it. The free surface is stress free.

The simulation has two kinds of steps, run with two inputs:

- Step 0, `column_init.i`, is a quasi-static gravity loading of the column on the first mesh. The
  cohesion is high (50 kPa), so that the soil stays elastic and only builds the geostatic
  stress. The velocities are zero.
- Steps 1 to 60, `column_step.i`, are dynamic. The cohesion is lowered to 1.5 kPa and the column
  collapses. Each step lasts $\Delta t$ and starts from the stress, strains and velocities of the
  previous one.

## Meshing: the particles and the alpha shape

The driver, `run_column_collapse.py`, starts from the nodes of a regular mesh of the half column,
which are the first particles. A particle is then only a position: gmsh does not keep the elements
from one step to the next. The class `AlphaShapeMesh` of `scripts/pfem/remeshing.py` calls the
function `gmsh.model.mesh.computeAlphaShape` at every step and writes the mesh `work/pfem.msh`.

The rigid boundaries of the problem form a +background model+, a square in which the soil can
move. It has two named curves, `bottom` and `symmetry`. After each remeshing, the mesh edges that
lie on these curves are put in the sidesets of the same names, and the remaining boundary edges of
the alpha shape form the sideset `free_surface`. The soil is the subdomain `pfem_volume`. The names
are used in the input file, for instance by the boundary conditions:

!listing examples/PFEM/column_collapse/column_step.i block=Mesh BCs

The alpha shape removes the elements whose circumradius exceeds $\alpha h$. A value of 1.2
removes the elements a little larger than the target size, which detaches the free surface
without creating holes in the bulk. The background is meshed at the size $h$ as well, because
gmsh uses its mesh to build the boundary of the alpha shape.

!alert note title=Gmsh version
`computeAlphaShape` [!citep](leyssens2024delaunay) is developed in the `alphashapes` branch of
gmsh, which has to be [compiled](pfem/installation.md).

## One step in Redback

A step is a standard Redback input on a `FileMesh`. For the dynamic steps, the solid mechanics
`Dynamic` physics solves the equations of motion with the Newmark method
[!citep](newmark1959method), here the average acceleration scheme ($\beta = 0.25$,
$\gamma = 0.5$), which is unconditionally stable. Gravity is a `Gravity` kernel.

!listing examples/PFEM/column_collapse/column_step.i block=Physics Kernels

The stress is computed by
[ComputeMultiPlasticityStressInitial](ComputeMultiPlasticityStressInitial.md) instead of
`ComputeMultiPlasticityStress`. As the mesh of a step is new, the stress, the elastic and the
plastic strains and the plastic internal parameter of the soil are not stored in the material
properties of a previous step. They are given as initial values, as functions of position
(`initial_stress`, `initial_elastic_strain`, `initial_plastic_strain` and `initial_internal`):

!listing examples/PFEM/column_collapse/column_step.i block=Materials/stress

The nine components of the tensors are listed in the order xx, yx, zx, xy, yy, zy, xz, yz, zz. The
tensors are symmetric and in plane strain, so that only `xx`, `xy`, `yy` and `zz` are transferred.
The functions that are named there, such as `stress_xx_fcn`, read the transferred state. They are
described in the next section. Because the input only gives the initial values, the same input is
valid at all the steps; the driver only overrides the parameters that depend on the previous
mesh.

## Transport of the state to the new mesh

The state that must be carried from one mesh to the next is the history of the soil, which is
stored at the quadrature points (QPs) of the old mesh, and the kinematics of the nodes. Two files
are written at the end of every step, and read by the next one.

### Sampling at the quadrature points

At the end of a step the old state is sampled at the QPs of the old mesh with
[QuadraturePointsPositions](QuadraturePointsPositions.md) and
[PositionsFunctorValueSampler](PositionsFunctorValueSampler.md):

!listing examples/PFEM/column_collapse/column_step.i block=Positions VectorPostprocessors

- `QuadraturePointsPositions` returns the coordinates of the QPs. 
- `PositionsFunctorValueSampler` evaluates the stress, the strains, the plastic internal
  parameter `mc_int` and the displacement at these points.
- `NodalValueSampler` samples the displacement, the velocity and the acceleration at the nodes.

### Displaced positions and the state files

The old QPs are given their positions at the end of the step, $\mathbf{x} + \mathbf{u}$, where
$\mathbf{u}$ is the sampled displacement. This is the place where the soil carrying the state is
at the beginning of the next step. The function `write_property_file` of
`scripts/pfem/transfer.py` writes them, with the quantities to carry, in the CSV file
`work/state.csv`: three columns of coordinates, then one column per quantity. The same is done for
the nodes in `work/kinematics.csv`, with the velocity and acceleration. A quantity that does not
exist in a step is written as zero: the velocity is zero after the quasi-static step 0.

### Reading on the new mesh: the nearest point

Both files are read by a PropertyReadFile in `voronoi` mode. In this mode
the first three columns of the file are the centers of a Voronoi tessellation, here the displaced
points, and the other columns are the data attached to these centers.

!listing examples/PFEM/column_collapse/column_step.i block=UserObjects/state UserObjects/kinematics

A function PiecewiseConstantFromCSV selects one column of the file,
and its value at a point is the value of the closest center:

!listing examples/PFEM/column_collapse/column_step.i block=Functions/stress_xx_fcn Functions/vel_x_fcn

This is the reprojection. For each QP of the new mesh the material evaluates
`stress_xx_fcn` and the others at the position of the QP, and gets the state of the closest old QP.
The new nodes are initialized the same way: the velocity and acceleration variables of the
`Dynamic` physics take their initial values from `vel_x_fcn` and the others, with `FunctionIC`.

!listing examples/PFEM/column_collapse/column_step.i block=ICs

The transfer is therefore a nearest neighbor projection. The old QPs are displaced with the
linear displacement field of their element, which puts them exactly at the QPs of the displaced
element. Where the new mesh keeps an element of the old one, the new QPs fall on the old ones and
the transfer is exact. Where the connectivity changes, a new QP takes the
value of an old QP at a distance of the order of the element size. 

### What the driver changes at each step

All parameters that depend on the previous mesh are given to MOOSE on the command line, so that
the inputs are never edited. The function `property_file_overrides` of `transfer.py` gives:

- the file name, the number of columns (`nprop`) and the number of centers (`nvoronoi`) of each
  `PropertyReadFile`;
- the column of each function, `Functions/<quantity>_fcn/column_number`.

and the driver also overrides `Mesh/file`, the `file_base` of the outputs and, for a dynamic step,
`Executioner/start_time` and `end_time`.

## The driver

The loop of `run_column_collapse.py` is the cycle described in the [PFEM page](pfem/index.md):

!listing examples/PFEM/column_collapse/run_column_collapse.py language=python start=for step in range(N_STEPS + 1): end=gmsh.finalize()

1. `mesh.remesh` triangulates the particles, writes the mesh and returns the particles.
2. `pfem.run_moose` runs the step. The MOOSE output is in `work/moose.log`, and the Exodus file of
   the step, with the final configuration, in `output/step_NNNN.e`.
3. `pfem.last_sample` reads the sampled QPs and nodes. `write_property_file` and
   `property_file_overrides` prepare the transfer to the next step.
4. `mesh.move_nodes` moves the particles by their displacement, with the gmsh function
   `advectMeshNodes`. The displacements come from `pfem.nodal_displacements`, which matches the
   nodes of the MOOSE mesh to the particles by their reference position. The match is exact up to
   the digits of the CSV output, and the function stops with an error if some particle has no
   matching node. `advectMeshNodes` also keeps the particles on the rigid boundaries and out of
   the rigid bodies; this is described with the
   [strip footing](pfem/strip_footing.md), whose boundaries move.

The quantities to transfer are the lists `STATE_VARIABLES` and `KINEMATIC_VARIABLES` at the head of
the script. A new quantity needs a function `<name>_fcn` in the input and its sampling in the
VectorPostprocessor.

## Results

!media media/pfem/column_collapse.mp4 id=fig:column_collapse caption=Collapse of the soil column.

The column collapses and spreads over the base. The particles that reach the ground keep sliding on
it, since the base is frictionless, and the free surface follows the deformed shape of the soil.

!bibtex bibliography
