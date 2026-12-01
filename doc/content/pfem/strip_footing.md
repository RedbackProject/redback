# Strip footing on an overconsolidated clay with PFEM

A rigid strip footing is pushed into an overconsolidated clay, described by the
[Modified Cam Clay model](modified_cam_clay/index.md), down to a depth of one footing width. The
footing is a rigid body that moves through the domain. The
[Particle Finite Element Method](pfem/index.md) represents it without meshing it, as a boundary
of the +background model+ that is moved at every step. This page explains the background model
and the way the particles are kept on the moving boundaries, then shows the deep penetration of
the footing. The inputs and the driver are in
`examples/PFEM/strip_footing/`; the [soil column](pfem/column_collapse.md) page explains the
transfer of the state between the meshes, which is the same here.

## The background model

The particles carry the soil, but they do not know where the rigid boundaries of the problem are:
the base of the domain, its lateral sides, the symmetry plane, and the footing. These boundaries
form a second gmsh model, the background model. It is the region in which the soil can be: the
rigid bodies are holes in it, and its boundary curves are the rigid boundaries. Each curve on which
a boundary condition is applied is a named physical curve.

!media media/pfem/footing_background.png id=fig:footing_background style=width:100%; caption=Background model of the strip footing (left) and PFEM mesh of the first step (right). The footing is the slot between the symmetry axis and `footing_side`, above `footing_base`. The top of the background is above the soil surface, so that the clay can heave; the boundary of the mesh that is not on a named curve is the sideset `free_surface`.

The background is used at three places in a step:

1. +Remeshing.+ `computeAlphaShape` builds the alpha shape of the particles and puts each
   boundary edge of the mesh that lies on a background curve into a sideset of the same name. The
   other boundary edges form the sideset `free_surface`, and the elements the subdomain
   `pfem_volume`. The input applies its boundary conditions to these names, whatever the mesh is.
   gmsh uses the mesh of the background to find these edges, so the background is meshed at the
   size of the particles.
2. +Moving boundaries.+ When the footing has moved, `AlphaShapeMesh.set_background` rebuilds
   the background with the footing at its new position. The curves must keep their tags and
   names, so that the sidesets of the next mesh have the same names.
3. +Moving the particles.+ `AlphaShapeMesh.move_nodes` moves the particles by their
   displacement against the new background, with `gmsh.model.mesh.advectMeshNodes` (next
   section).

The order of a step in `run_strip_footing.py` is therefore: remesh, solve, sample, move the
footing, then move the particles:

!listing examples/PFEM/strip_footing/run_strip_footing.py language=python start=        # Move the footing, then the particles against its new position end=        penetration = (step + 1) * INCREMENT

### Boundary conditions on the moving footing

The footing is not meshed, so the input loads the clay through the sidesets that the footing
creates:

!listing examples/PFEM/strip_footing/footing_step.i block=BCs

The base of the footing is rough: its particles move down with the footing and do not slide.
The side of the footing is frictionless: its particles are fixed horizontally and slide
vertically along it. The driver sets the function of `footing_y` at every step, so that the
footing moves down by `INCREMENT` over the step. The force on the footing is the reaction on
`footing_base`, computed by a `SidesetReaction` postprocessor.

### Keeping the particles on and out of the rigid boundaries

At the end of a step the particles move by the displacement computed by Redback.
`advectMeshNodes` does not just add the displacement to the positions; it treats two kinds of
particles differently:

- A particle on a rigid boundary, i.e. a node of an edge of a named sideset, is projected onto the
  nearest edge of the background mesh. It stays exactly on the boundary, even when that boundary
  has moved, and round-off errors do not accumulate over the steps. The particles of the footing
  base, displaced by the boundary condition, land on the new base.
- Any other particle whose displacement crosses a background edge is stopped at the crossing. A
  particle of the free surface that would enter the footing, for instance at its corner, where
  no boundary condition holds it, stays at the surface of the footing instead. The next alpha
  shape then puts it into the sideset of the footing, and its boundary condition applies.


## Model

The footing is 0.4 m wide ($B$) and starts 0.02 m below the surface, one element, so that the
clay lies against its side from the first step. It is pushed down by 0.4 m, one footing width. The
clay layer is 2.5 m thick and 2 m wide (half model).

!table id=tab:footing_parameters caption=Parameters of the strip footing.
| Parameter | Value | Unit |
| :- | -: | :- |
| Footing width $B$ | 0.4 | m |
| Slope of the critical state line $M$ | 1.0 | – |
| Modified compression index $\lambda^*$ | 0.1 | – |
| Modified swelling index $\kappa^*$ | 0.02 | – |
| Poisson's ratio $\nu$ | 0.3 | – |
| Density $\rho$ | 1800 | kg/m³ |
| Eroded thickness - that generates the OCR| 2 | m |
| Particle spacing along the path of the footing | 0.02 | m |
| Largest particle spacing | 0.15 | m |
| Alpha shape parameter $\alpha$ | 1.3 | – |
| Penetration per step | 0.005 | m |
| Number of steps | 80 | – |

The clay is drained and dry. It was normally consolidated under $K_0$ conditions, then 2 m of it
were eroded. Its preconsolidation pressure is that of the former overburden, so that the
overconsolidation ratio decreases from infinity at the surface to 1.8 at the base of the layer.
The driver computes this initial state at the particles (`initial_state`) and writes it to the
state file read by the first step. Step $-1$ holds the footing still and brings this state to
equilibrium on the first PFEM mesh.

!listing examples/PFEM/strip_footing/footing_step.i block=UserObjects/mcc Materials/elasticity

## Results

!media media/pfem/strip_footing.mp4 id=fig:strip_footing_video caption=Accumulated deviatoric plastic strain and PFEM mesh during the penetration of the footing. The model is mirrored about the symmetry axis and the color scale stops at 1.

!media media/pfem/strip_footing_snapshots.png id=fig:strip_footing_snapshots style=width:100%; caption=Accumulated deviatoric plastic strain and PFEM mesh when the footing has penetrated $0.25\,B$, $0.5\,B$ and $B$. The model is mirrored about the symmetry axis. The color scale stops at 1; the strain is larger at the corners of the footing. The dashed line is the initial ground surface.

The plastic strain starts at the corners of the footing and spreads along its side as it goes down. The clay is displaced downward and sideways, and a plastic zone grows under the footing base. The ground surface next to the footing is dragged down with it. The mesh follows the footing: the particles are closest along its path, where the strain gradients are largest, and the elements are larger away from it.
