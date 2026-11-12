# SolidMechanicsHardeningLinear

!syntax description /UserObjects/SolidMechanicsHardeningLinear

## Description

Strength parameter (cohesion, friction angle, tensile strength, ...) of a plastic model of
`ComputeMultiPlasticityStress` that varies linearly with the internal parameter $\kappa$ of the
model, between the initial value $v_0$ (`value_0`) and the residual value $v_{res}$
(`value_residual`):

\begin{equation}
v(\kappa) =
\begin{cases}
v_0 & \kappa \leq \kappa_0 , \\
v_0 + (v_{res} - v_0) \dfrac{\kappa - \kappa_0}{\kappa_{lim} - \kappa_0} & \kappa_0 < \kappa < \kappa_{lim} , \\
v_{res} & \kappa \geq \kappa_{lim} ,
\end{cases}
\end{equation}

with $\kappa_0$ = `internal_0` and $\kappa_{lim}$ = `internal_limit` $> \kappa_0$. It is the
piecewise linear counterpart of `SolidMechanicsHardeningCubic`, with the same parameters.
$v_{res} < v_0$ gives softening and $v_{res} > v_0$ hardening.

The derivative $\mathrm d v / \mathrm d \kappa$ is discontinuous at $\kappa_0$ and
$\kappa_{lim}$, which can slow the convergence of the return map when a step crosses one of them;
`SolidMechanicsHardeningCubic` is smooth there.

## Example Input File Syntax

!listing tests/hardening_models/hardening_linear.i block=UserObjects

!syntax parameters /UserObjects/SolidMechanicsHardeningLinear

!syntax inputs /UserObjects/SolidMechanicsHardeningLinear

!syntax children /UserObjects/SolidMechanicsHardeningLinear
