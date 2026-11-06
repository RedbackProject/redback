# SolidMechanicsPlasticHSShear

!syntax description /UserObjects/SolidMechanicsPlasticHSShear

## Description

Shear hardening surface of the [Hardening Soil model](hardening_soil/index.md)
[!citep](schanz1999hardening, plaxis_material_models), with its Mohr–Coulomb failure, for
`ComputeMultiPlasticityStress`. It is usually combined with
[SolidMechanicsPlasticHSCap](SolidMechanicsPlasticHSCap.md) (`plastic_models = 'hs cap'`).

### Stiffness and strength

$E_{50}$ and $E_{ur}$ depend on the confining pressure $\sigma'_3$ through
[!eqref](hardening_soil/index.md#eq:hs_stress_level), evaluated at the current stress. The
failure deviator follows Mohr–Coulomb, and the asymptote of the hyperbola is $q_a$:

\begin{equation}
q_f = \frac{2 \sin\varphi}{1 - \sin\varphi} \left( c \cot\varphi + \sigma'_3 \right), \qquad
q_a = \frac{q_f}{R_f}, \qquad E_i = \frac{2 E_{50}}{2 - R_f} .
\end{equation}

$\varphi$ and $c$ correspond to the Mohr-Coulomb strength parameters and $R_f$ is the failure ratio
that corresponds to the ratio of the ultimate deviatoric stress $q_f$ and the asymptotic deviatoric stress $q_a$. 

!media media/hardening_soil/hs_hyperbolic.png id=fig:hs_hyperbolic style=width:65%;margin-left:auto;margin-right:auto; caption=Drained triaxial compression: hyperbola of initial stiffness $E_i$ and asymptote $q_a$, cut at the failure deviator $q_f$; $E_{50}$ is the secant modulus at $q_f/2$, and unloading–reloading follows $E_{ur}$.

### Yield function

The yield function described in [!citep](plaxis_material_models) is a strain: the plastic shear strain that the
hyperbolic stress–strain law of a drained triaxial test would give, minus the hardening parameter
$\gamma^p$,

\begin{equation}
\bar f(q) = \frac{2}{E_i} \frac{q}{1 - q/q_a} - \frac{2 q}{E_{ur}} , \qquad f = \bar f(q) - \gamma^p .
\end{equation}

The Redback implementation multiplies it by $E_{50}$ (stress units) and caps the hardening parameter at its failure
value $\gamma^p_f = \bar f(q_f)$:

\begin{equation}
F = E_{50} \left( \bar f(q) - \min(\gamma^p, \gamma^p_f) \right) .
\end{equation}

The surface hardens with $\gamma^p$ until it reaches the Mohr–Coulomb criterion $q = q_f$, and is
then perfectly plastic. Failure is part of the same surface rather than a separate Mohr–Coulomb
model, whose flow direction would be parallel to the shear one at the intersection.

### Stress variables

The deviator is $q = S_3 - S_1$, where $S_3$ and $S_1$ are smooth approximations of the maximum and
minimum principal stresses.

### Smooth approximation of the principal stresses

$\max(\sigma_1, \sigma_2, \sigma_3)$ is not differentiable where two principal stresses are equal,
which is the case on the triaxial edges of the Mohr–Coulomb hexagon, where the standard tests lie.
The gradient of the maximum with respect to the stress is the direction of the largest principal
stress, which is not unique when two principal stresses are equal: the flow direction jumps across the edge, and the Newton iterations
of the return map lose their derivative.

$S_3$ and $S_1$ replace the maximum and minimum by a log-sum-exp average of the principal stresses
$\sigma_k$:

\begin{equation}
S_3 = \delta \ln \left( \frac13 \sum_{k=1}^{3} e^{\sigma_k/\delta} \right), \qquad
S_1 = -\delta \ln \left( \frac13 \sum_{k=1}^{3} e^{-\sigma_k/\delta} \right),
\end{equation}

where $\delta$ = `edge_smoothing` is a stress ($10^{-3} p^{ref}$ by default). Each principal
stress contributes to the gradient with a weight proportional to $e^{\sigma_k/\delta}$, so
principal stresses more than a few $\delta$ below the maximum have no influence. This rounds the
edges of the hexagon over a width of order $\delta$: the surface is smooth everywhere, and at a
triaxial edge the plastic flow splits equally between the two equal principal stresses
([!ref](fig:hs_edge_smoothing)). 

!media media/hardening_soil/hs_edge_smoothing.png id=fig:hs_edge_smoothing style=width:45%;margin-left:auto;margin-right:auto; caption=Mohr–Coulomb section at constant $p'$ (dashed) and its smoothed version (solid), with $\delta$ exaggerated. $S_3$ and $S_1$ lie within $\delta \ln 3$ of the extreme principal stresses, which also moves the smoothed surface slightly outwards.

### Flow rule

The plastic potential is non-associated,

\begin{equation}
g = \frac{S_3 - S_1}{2} + \frac{S_3 + S_1}{2} \sin\psi_m ,
\end{equation}

where $\psi_m$ is the mobilised dilatancy angle.  Since the gradients of $S_3$ and $S_1$ each have
unit trace, the plastic volumetric strain rate is $\dot\varepsilon^p_v = \dot\lambda \sin\psi_m$
(tension positive): the soil dilates when $\psi_m > 0$ and contracts when $\psi_m < 0$. Unlike
the Mohr–Coulomb model, where the dilatancy angle is constant, $\psi_m$ evolves with the stress
ratio.

*Mobilised friction angle.* $\varphi_m$ is the friction angle for which the current stress would lie
on the Mohr–Coulomb criterion. It measures how far the stress is from failure,

\begin{equation}
\sin\varphi_m = \frac{S_3 - S_1}{2 c \cot\varphi - S_1 - S_3} ,
\end{equation}

and increases from 0 for an isotropic stress to $\varphi$ at failure ($q = q_f$); it is capped at
$\varphi$.

*Rowe's stress–dilatancy.* [!citet](rowe1962stress) relates the dilatancy to the mobilised friction:

\begin{equation}
\sin\psi_m = \frac{\sin\varphi_m - \sin\varphi_{cv}}{1 - \sin\varphi_m \sin\varphi_{cv}} , \qquad
\sin\varphi_{cv} = \frac{\sin\varphi - \sin\psi}{1 - \sin\varphi \sin\psi} .
\end{equation}

$\varphi_{cv}$ is the critical-state friction angle, at which the soil shears at constant volume.
It is not an input: it follows from $\varphi$ and the dilation angle at failure $\psi$
(`dilation_angle`), so that $\psi_m = \psi$ at failure. Below $\varphi_{cv}$, Rowe's relation
gives contraction ($\psi_m < 0$); above it, dilation.

*Cut-offs* (`dilatancy = hs`). Following [!citet](plaxis_material_models), $\psi_m = 0$ when
$\sin\varphi_m < \frac34 \sin\varphi$ or when Rowe's value is negative. With $\psi > 0$ the shear
surface therefore never produces plastic contraction; the volumetric compaction is left to the
cap. If $\psi \le 0$, Rowe's relation is not used and $\psi_m = \psi$ above the
$\frac34 \sin\varphi$ threshold.

*HSsmall contraction* (`dilatancy = hssmall`). Below $\varphi_{cv}$, the zero cut-off is replaced
by the contractive dilatancy of [!citet](li2000dilatancy), as in the HSsmall model of
[!citet](plaxis_material_models), so that shearing below the critical state compacts the soil.
This option needs $\psi \ge 0$.

!media media/hardening_soil/hs_dilatancy.png id=fig:hs_dilatancy style=width:65%;margin-left:auto;margin-right:auto; caption=Mobilised dilatancy against mobilised friction. Above $\varphi_{cv}$ both options follow Rowe's relation up to $\psi$ at failure; below, `hs` gives no plastic volume change and `hssmall` a small contraction.

### Hardening

The internal parameter is $\gamma^p$, incremented by the plastic multiplier. On the compression
edge it equals the plastic shear strain $\gamma^p = -(2\varepsilon^p_1 - \varepsilon^p_v)$ of
[!citet](schanz1999hardening). With
[ComputeHSSmallMultiPlasticityStress](ComputeHSSmallMultiPlasticityStress.md) the increment is
multiplied by the HSsmall factor $h_i$. $\gamma^p$ starts at zero, or from `initial_internal` of
[ComputeMultiPlasticityStressInitial](ComputeMultiPlasticityStressInitial.md).

### Limitations

- $E_{50}$ and $E_{ur}$ use the current stress, while the elasticity tensors use the old one; they
  coincide at constant $\sigma'_3$.
- ...

## Example Input File Syntax

!listing tests/hs_standard/cap/ctc.i block=UserObjects/hs

!syntax parameters /UserObjects/SolidMechanicsPlasticHSShear

!syntax inputs /UserObjects/SolidMechanicsPlasticHSShear

!syntax children /UserObjects/SolidMechanicsPlasticHSShear

!bibtex bibliography
