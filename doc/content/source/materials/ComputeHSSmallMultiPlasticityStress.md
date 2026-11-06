# ComputeHSSmallMultiPlasticityStress

!syntax description /Materials/ComputeHSSmallMultiPlasticityStress

## Description

`ComputeMultiPlasticityStress` with the accelerated hardening of the HSsmall model
[!citep](benz2007small). It completes the HSsmall configuration of the
[Hardening Soil model](hardening_soil/index.md), together with
[ComputeHSSmallElasticityTensor](ComputeHSSmallElasticityTensor.md).

### Why the hardening is accelerated

The shear and cap surfaces of the Hardening Soil model harden from the start of primary loading,
and their hardening laws are calibrated with the unloading–reloading stiffness $E_{ur}$. With the
small-strain elasticity, which is stiffer, the full plastic strain of the Hardening Soil model
would be added to a smaller elastic strain, and the small-strain stiffness would be lost in virgin
loading. Benz rewrites both hardening laws with a factor $h_i \ge 1$:

\begin{equation}
\Delta\gamma^p = h_i\,\Delta\lambda_s , \qquad \Delta p_p = h_i\,\Delta\lambda_c\,h_{pp} , \qquad
h_i = G_m^{\,1 + E_{ur}/E_i} , \qquad E_i = \frac{2 E_{50}}{2 - R_f} ,
\end{equation}

with $\Delta\lambda_s$, $\Delta\lambda_c$ the plastic multipliers of the shear and cap surfaces and
$G_m$ the stiffness multiplier of the elasticity tensor. The plastic strain needed to reach a given
stress is divided by $h_i$. Once $G_m = 1$ (beyond the virgin cut-off strain), $h_i = 1$ and the
Hardening Soil laws are recovered; in practice $h_i$ acts only in virgin loading
([!ref](fig:hs_small_hardening)).

!media media/hardening_soil/hs_small_hardening.png id=fig:hs_small_hardening style=width:70%;margin-left:auto;margin-right:auto; caption=Stiffness multiplier $G_m$ and hardening factor $h_i$ along virgin loading. Both reach 1 at the cut-off strain $\gamma_c$, beyond which the Hardening Soil hardening laws apply.

### Implementation

- The hardening potentials of every [SolidMechanicsPlasticHSShear](SolidMechanicsPlasticHSShear.md)
  and [SolidMechanicsPlasticHSCap](SolidMechanicsPlasticHSCap.md) in `plastic_models` are
  multiplied by $h_i$; other plastic models are unchanged. $E_{50}$, $E_{ur}$ and $R_f$ are taken
  from the shear model.
- $h_i$ uses the stiffness multiplier `hs_stiffness_multiplier` of the previous step. It is
  constant within a step, so the consistent tangent of `ComputeMultiPlasticityStress` remains
  exact.
- The internal parameters keep their relation to the stress, while the plastic strain of a step is
  their increment divided by $h_i$: with $h_i > 1$, $\gamma^p$ and $\varepsilon_{vc}$ are hardening
  variables rather than plastic strains.
- In isotropic compression there is no deviatoric strain, $G_m$ stays at $G_0/G_{ur}$, and the cap
  plastic strain is divided by the initial $h_i$ throughout.

All the parameters are those of
[ComputeMultiPlasticityStressInitial](ComputeMultiPlasticityStressInitial.md), from which it
derives: the initial stress, strains and internal parameters are set as there.

## Example Input File Syntax

!listing examples/geotechnics/triaxial/HS-Hostun/cyclic.i block=Materials/stress_hs

!syntax parameters /Materials/ComputeHSSmallMultiPlasticityStress

!syntax inputs /Materials/ComputeHSSmallMultiPlasticityStress

!syntax children /Materials/ComputeHSSmallMultiPlasticityStress

!bibtex bibliography
