# Particle Finite Element Method

The Particle Finite Element Method (PFEM) simulates problems in which the soil undergoes
displacements far larger than the size of an element: the collapse of a slope or of a column, the
penetration of a foundation or of a pile, a landslide
[!citep](idelsohn2004particle, onate2004particle). A standard Lagrangian finite element mesh
cannot follow such deformations, because its elements get distorted until the solve fails.
Redback does not need a dedicated PFEM solver to do it. A MOOSE simulation advances the soil by
one time step on a mesh, and a short Python driver builds a new mesh with gmsh  [!citep](geuzaine2009gmsh), which
implements the alpha shape and Delaunay refinement of [!citet](leyssens2024delaunay), from the displaced particles
and gives it the state of the soil. This page describes the principle; the
[soil column collapse](pfem/column_collapse.md) example shows the implementation in detail, and
[PFEM installation and use](pfem/installation.md) explains how to run it.

## Principle

The soil is a cloud of particles. Each particle is a node of the finite element mesh, but the
connectivity of the mesh does not belong to the soil: it is rebuilt at every step from the
current positions of the particles. A step of the method is
([fig:pfem_cycle]):

!media media/pfem/schema_pfem.png id=fig:pfem_cycle style=width:100%; caption=One step of the PFEM, from [!citet](delpierre2026modelling). The particles are triangulated (step 1); the triangulation fills the convex hull of the cloud, with flat elements along its boundary (detail). The alpha shape keeps the elements that belong to the material (step 2), and the boundary edges are sorted into the rigid boundaries and the free surface (step 3). The displacements of the particles are computed on this mesh (step 4), and the particles move to their new positions, carrying the state variables, which are remapped onto the next mesh (step 5).

1. +Remesh+. The particles are triangulated (Delaunay triangulation) and the
   elements that do not belong to the soil are removed with the alpha shape criterion
   [!citep](edelsbrunner1983shape): an element is kept if its circumradius is smaller than
   $\alpha h$, where $h$ is the target mesh size and $\alpha$ a parameter of order one. Where
   the soil is detached from itself, such as at a free surface or between two blocks, the
   triangles are larger than $\alpha h$ and disappear. The edges that remain on the boundary of the
   mesh and are not on a rigid wall form the free surface. Redback uses the alpha shape and
   Delaunay refinement of gmsh developed for the PFEM by
   [!citet](leyssens2024delaunay, leyssens2025particle).
2. +Solve+. Redback solves the equations of motion on this mesh for one time step, with the usual
   Lagrangian small strain element formulation and the constitutive law of the soil.
3. +Move+. The particles move by their displacement during the step. The mesh of the step is
   discarded.
4. +Transfer+. The state of the soil, that is the stress, the plastic strain and internal
   variables, the velocity and the acceleration, was carried by the old mesh and must be given to
   the next one. It is sampled at the quadrature points and at the nodes of the old mesh, and the
   new mesh reads it back.

!media media/pfem/alpha_shape_remove_element.png id=fig:alpha_shape style=width:60%;margin-left:auto;margin-right:auto; caption=Alpha shape of a small cloud of particles, from [!citet](delpierre2026modelling). The Delaunay triangulation also contains the flat element on the right (red), whose circumradius is much larger than the particle spacing: the alpha shape removes it, and the free surface follows the particles.

In the Redback implementation, steps 1 to 3 of [fig:pfem_cycle] are done by gmsh, step 4 by
Redback, and step 5 by the Python module `pfem` together with MOOSE objects that sample and read
the state.

Because the displacement of the particles within a step is small compared with the mesh size, the
equations of each step are the small-strain, incremental ones, the same as for a standard
simulation. The large deformation of the soil comes from the accumulation of the displacements
step after step, with the geometry updated at each of them (updated Lagrangian description). No
displacement is kept from one step to the next: every step starts with zero displacement on its
own mesh.

## What is done where

| Task | Tool |
| :- | :- |
| Triangulation of the particles, alpha shape, boundary names | gmsh (`alphashapes` branch), called by `scripts/pfem/remeshing.py` |
| Equations of motion and constitutive law | Redback, with the solid mechanics module of MOOSE |
| Sampling of the state at the end of a step | MOOSE: [QuadraturePointsPositions](QuadraturePointsPositions.md), [PositionsFunctorValueSampler](PositionsFunctorValueSampler.md), [NodalValueSampler](NodalValueSampler.md) |
| Reading of the state in the next step | MOOSE: [PropertyReadFile](PropertyReadFile.md), [PiecewiseConstantFromCSV](PiecewiseConstantFromCSV.md) |
| Loop over the steps, files, command-line overrides | Python, `scripts/pfem/` and `run_*.py` |

PFEM needs no object that is specific to it in Redback: the state is given to the next step through
the initial value parameters of
[ComputeMultiPlasticityStressInitial](ComputeMultiPlasticityStressInitial.md) and the initial
conditions of the velocities. Every step is an independent MOOSE run, started with the parameters
that the driver overrides on the command line.

## Examples

- [Collapse of a soil column](pfem/column_collapse.md): dynamic collapse of a cohesive soil column
  on a frictionless base, which the other pages use to explain the method.
- [Strip footing on an overconsolidated clay](pfem/strip_footing.md): a rigid footing pushed into
  a Modified Cam Clay, which explains how a moving rigid body is represented by the background
  model.


!bibtex bibliography
