# Shear strength reduction: stability of a slope

The shear strength reduction method computes the factor of safety of a slope with the same
elastoplastic finite element model as a deformation analysis
[!citep](zienkiewicz1975associated, griffiths1999slope, dawson1999slope). Redback provides it for
the Mohr-Coulomb models of `ComputeMultiPlasticityStress` with
[SolidMechanicsHardeningTime](SolidMechanicsHardeningTime.md). This page describes the method and
applies it to a homogeneous slope, whose factor of safety is compared with Bishop's simplified
method [!citep](bishop1955use).

## Method

The factor of safety $F_s$ of a slope is the factor by which the shear strength of the soil must
be divided to bring the slope to the verge of failure. For a Mohr-Coulomb soil with cohesion $c'$
and friction angle $\varphi'$, the reduced parameters for a strength reduction factor $F$ are

\begin{equation}
c'_r = \frac{c'}{F} , \qquad \tan\varphi'_r = \frac{\tan\varphi'}{F} ,
\end{equation}

so that the shear strength $\tau_f = c' + \sigma'_n \tan\varphi'$ is divided by $F$ on every
plane, whatever the normal stress $\sigma'_n$. This is the definition of the factor of safety used
by the limit equilibrium methods, which makes the two results comparable.

The slope is loaded by gravity, and $F$ is then increased step by step, with the loading
unchanged. At each step the stresses that exceed the reduced strength are returned to the reduced
yield surface and redistributed. As long as $F < F_s$ an equilibrium is found. Failure is reached
when no stress field can both be in equilibrium with gravity and respect the reduced strength: the
displacements grow without bound and the nonlinear solve no longer converges
[!citep](griffiths1999slope). $F_s$ is the largest $F$ for which the solve converges.

Unlike the limit equilibrium methods, no shape or position of the slip surface is assumed: the
failure mechanism is a result of the computation.

### Implementation

`SolidMechanicsHardeningTime` is a hardening model. It uses the time of a `Transient` simulation as the loading parameter,

\begin{equation}
F = 1 + t ,
\end{equation}

and returns $c'/F$, or $\arctan(\tan\varphi'/F)$ with `reduce_tangent = true`. The time step is
the increment of $F$. When a solve fails, the `Transient` executioner cuts the time step and tries
again from the last converged step, until the step reaches `dtmin`; the simulation then stops with
the error `Solve failed and timestep already at or below dtmin`, which is the expected end of a
strength reduction. `dtmin` is the resolution of $F_s$.


## Example

The input is `examples/geotechnics/cases/slope_stability/test_slope_m.i`.

### Model

A homogeneous slope of height $H$ = 10 m and inclination 30° (10 m over 17.321 m) is modelled in
plane strain. The model is 47.321 m wide; the ground is 10 m thick at the foot of the slope and
20 m behind the crest. The base is fixed and the lateral boundaries are fixed horizontally. The
mesh has 2858 linear triangles of about 1 m.

!table id=tab:slope_parameters caption=Parameters of the slope.
| Parameter | Symbol | Value | Unit |
| :- | :- | -: | :- |
| Young's modulus | $E'$ | 20 | MPa |
| Poisson's ratio | $\nu'$ | 0.3 | – |
| Cohesion | $c'$ | 20 | kPa |
| Friction angle | $\varphi'$ | 25 | ° |
| Dilation angle | $\psi$ | 25 | ° |
| Density | $\rho$ | 1937 | kg/m³ |

The flow rule is associated ($\psi = \varphi'$) and the soil is dry, with a unit weight
$\gamma = \rho g$ = 19 kN/m³.

!listing examples/geotechnics/cases/slope_stability/test_slope_m.i block=UserObjects Materials

### Load case

The time runs from $t = 0$ with steps of 0.05 and `dtmin = 0.01`. Gravity is applied in the first
step, on a stress-free slope. The following steps only
reduce the strength. The crest displacement is recorded at each step.

!listing examples/geotechnics/cases/slope_stability/test_slope_m.i block=Executioner

### Reference

`bishop.py` computes the factor of safety of the same slope with Bishop's simplified method of
slices [!citep](bishop1955use), by a search over the centre and the radius of circular slip
surfaces: $F_s$ = 1.948, for a circle of radius 20.85 m through the toe.

### Results

`plot.py` draws [!ref](fig:slope_stability) from the CSV and Exodus outputs.

!media media/shear_strength_reduction/slope_stability.png id=fig:slope_stability style=width:80%;margin-left:auto;margin-right:auto; caption=Top: displacement of the crest against the strength reduction factor. Bottom: displacement accumulated since the gravity loading at the last converged step, with the critical circle of Bishop's simplified method.

- The crest displacement increases slowly up to $F \approx 1.9$, and then diverges. The last
  converged step is $F$ = 2.075 and the solve fails at $F$ = 2.085: $F_s$ = 2.08.
- This is 6.5 % above Bishop's simplified method. The displacement departs from its slow growth at
  the Bishop value.
- The failure mechanism is a rotation of the soil above a surface through the toe, which
  coincides with Bishop's critical circle.

The linear triangles are stiff in plastic flow and overestimate the collapse load; a finer mesh or
quadratic elements bring $F_s$ down. The result also depends on the criterion of non-convergence
(`nl_abs_tol`, `nl_rel_tol`, `nl_max_its`), as discussed by [!citet](griffiths1999slope).

!bibtex bibliography
