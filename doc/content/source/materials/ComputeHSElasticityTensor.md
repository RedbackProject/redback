# ComputeHSElasticityTensor

!syntax description /Materials/ComputeHSElasticityTensor

## Description

Unloading–reloading elasticity of the [Hardening Soil model](hardening_soil/index.md)
[!citep](plaxis_material_models): an isotropic elasticity tensor with the Young's modulus

\begin{equation}
E_{ur} = E_{ur}^{ref} \left( \frac{c \cos\varphi + \sigma'_3 \sin\varphi}{c \cos\varphi + p^{ref} \sin\varphi} \right)^m
\end{equation}

and the constant Poisson's ratio $\nu_{ur}$, so that the bulk and shear moduli scale together.
This is the stress-dependent stiffness law of the model
[!eqref](hardening_soil/index.md#eq:hs_stress_level), with $E^{ref}$ = `Eur_ref`.

### Stress dependence

The same law applies to $E_{50}$ in
[SolidMechanicsPlasticHSShear](SolidMechanicsPlasticHSShear.md) and to $G_0$ in
[ComputeHSSmallElasticityTensor](ComputeHSSmallElasticityTensor.md), with the reference moduli
`E50_ref` and `G0_ref`. The bulk moduli of
[SolidMechanicsPlasticHSCap](SolidMechanicsPlasticHSCap.md) follow it with the mean pressure $p$
in place of $\sigma'_3$.

- $p^{ref}$ (`p_ref`) is not a material property but the pressure at which the reference moduli
  are measured, commonly 100 kPa, about the atmospheric pressure. A different $p^{ref}$ describes
  the same soil only if the reference moduli are rescaled with it.
- $m$ is typically between 0.5 for sands and 1 for soft clays [!citep](plaxis_material_models).
- $c$ and $\varphi$ are the Mohr–Coulomb cohesion and friction angle. For $c = 0$ the law is
  $E = E^{ref} (\sigma'_3 / p^{ref})^m$, and the stiffness vanishes at zero confinement. With
  cohesion, dividing the numerator and the denominator by $\sin\varphi$ gives
  $E = E^{ref} \left[ (\sigma'_3 + c\cot\varphi) / (p^{ref} + c\cot\varphi) \right]^m$: the soil
  is as stiff as a cohesionless soil under the extra confinement $c\cot\varphi$, and its stiffness
  stays positive at $\sigma'_3 = 0$. On the $\sigma'$ axis, $-c\cot\varphi$ is where the
  Mohr–Coulomb envelope meets $\tau = 0$.
- $\sigma'_3$ is the minor compressive principal effective stress, bounded from below by
  `min_confining_stress`.

The modulus is evaluated with the stress at the end of the previous step: within a step the
elasticity tensor is constant, which suits the incremental stress update of
`ComputeMultiPlasticityStress`, $\boldsymbol\sigma = \boldsymbol\sigma_n + \mathbb C :
\Delta\boldsymbol\varepsilon^e$, and keeps its Jacobian exact for the elastic part. This forward
Euler integration of the stress dependence has a first-order error in the step size, which
vanishes at constant $\sigma'_3$.

With [ComputeMultiPlasticityStressInitial](ComputeMultiPlasticityStressInitial.md), the initial
stress is the old stress of the first step, so the modulus is evaluated at it from the first step.
From a zero initial stress, `min_confining_stress` must be positive when $c = 0$.

## Example Input File Syntax

!listing tests/hs_standard/cap/ctc.i block=Materials/elasticity

!syntax parameters /Materials/ComputeHSElasticityTensor

!syntax inputs /Materials/ComputeHSElasticityTensor

!syntax children /Materials/ComputeHSElasticityTensor

!bibtex bibliography
