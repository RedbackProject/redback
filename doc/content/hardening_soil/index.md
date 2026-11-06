# Hardening Soil model

Redback implements the Hardening Soil model (HS) of [!citet](schanz1999hardening) and its
small-strain extension (HSsmall) of [!citet](benz2007small). The model is assembled from MOOSE building blocks: two plastic
models for the multi-surface return map of `ComputeMultiPlasticityStress`, a stress-dependent
elasticity tensor and, for HSsmall, a stress material that accelerates the hardening at small
strains which is a core feature of this model.

## Components

| Object | Role |
| :- | :- |
| [SolidMechanicsPlasticHSShear](SolidMechanicsPlasticHSShear.md) | shear hardening surface (hyperbolic stress–strain law), Mohr–Coulomb failure, Rowe dilatancy |
| [SolidMechanicsPlasticHSCap](SolidMechanicsPlasticHSCap.md) | cap surface, volumetric hardening calibrated on the oedometer stiffness |
| [ComputeHSElasticityTensor](ComputeHSElasticityTensor.md) | unloading–reloading elasticity, $E_{ur}$ depending on the minor principal stress |
| [ComputeHSSmallElasticityTensor](ComputeHSSmallElasticityTensor.md) | HSsmall elasticity: degradation of $G_0$ with the strain history |
| [ComputeMultiPlasticityStressInitial](ComputeMultiPlasticityStressInitial.md) | `ComputeMultiPlasticityStress` with an initial stress, strains and internal parameters |
| [ComputeHSSmallMultiPlasticityStress](ComputeHSSmallMultiPlasticityStress.md) | `ComputeMultiPlasticityStressInitial` with the HSsmall accelerated hardening |

The two configurations are:

- HS: `ComputeHSElasticityTensor` and `ComputeMultiPlasticityStress` (or
  `ComputeMultiPlasticityStressInitial` for an initial state) with `plastic_models = 'hs cap'`;
- HSsmall: `ComputeHSSmallElasticityTensor` and `ComputeHSSmallMultiPlasticityStress` with the same
  plastic models.

The shear surface can be used alone (`plastic_models = hs`) when the volumetric hardening is not
needed.

The two surfaces bound the elastic domain ([!ref](fig:hs_yield_surfaces)). Each expands with its
own hardening variable: the shear locus with the plastic shear strain $\gamma^p$, up to the
Mohr–Coulomb failure line, and the cap with the preconsolidation pressure $p_p$.

!media media/hardening_soil/hs_yield_surfaces.png id=fig:hs_yield_surfaces style=width:70%;margin-left:auto;margin-right:auto; caption=Yield surfaces in triaxial compression: current shear locus and cap (solid) bounding the elastic domain, and their hardened positions (dashed).

## Conventions

Stresses are effective and tension positive, as in MOOSE. $\sigma_1 \le \sigma_2 \le
\sigma_3$ are the principal stresses, so that $\sigma_1$ is the most compressive one. A prime
denotes a compression-positive magnitude, such as the confining pressure $\sigma'_3 = -\sigma_3$.

## Stress-dependent stiffness

A core idea of the model is that the stiffness of a soil grows with its confinement. Each modulus
is given at a reference pressure $p^{ref}$ and scales with the confining pressure $\sigma'_3$ as

\begin{equation}
\label{eq:hs_stress_level}
E = E^{ref} \left( \frac{c \cos\varphi + \sigma'_3 \sin\varphi}{c \cos\varphi + p^{ref} \sin\varphi} \right)^m ,
\end{equation}

where the power $m$ sets how strongly the stiffness depends on the stress
([!ref](fig:hs_stress_dependency)). The parameters of this law are detailed in
[ComputeHSElasticityTensor](ComputeHSElasticityTensor.md).

!media media/hardening_soil/hs_stress_dependency.png id=fig:hs_stress_dependency style=width:65%;margin-left:auto;margin-right:auto; caption=Stiffness against the confining pressure for $m$ = 1 and $m$ = 0.5, without and with cohesion.

## Typical input

HS with shear and cap surfaces, for a drained triaxial test from a normally consolidated state:

!listing tests/hs_standard/cap/ctc.i block=UserObjects Materials

The cap and shear surfaces intersect: the corner return of `ComputeMultiPlasticityStress` needs
`deactivation_scheme = safe`.

## Examples

[Hostun sand examples](hardening_soil/examples/index.md): drained triaxial compression with the
Hardening Soil and HSsmall models, and a drained cyclic triaxial test, compared with reference
computations and test data.

!bibtex bibliography
