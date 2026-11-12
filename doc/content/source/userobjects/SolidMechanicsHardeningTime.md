# SolidMechanicsHardeningTime

!syntax description /UserObjects/SolidMechanicsHardeningTime

## Description

Strength parameter of the
[shear strength reduction method](shear_strength_reduction/index.md). It is used like
`SolidMechanicsHardeningConstant`, as the cohesion, friction angle or dilation angle of a plastic
model of `ComputeMultiPlasticityStress`, but the parameter decreases with the simulation time $t$
instead of being constant. It does not depend on the internal parameter of the plastic model:
there is no hardening.

The time $t$ defines the strength reduction factor

\begin{equation}
F = 1 + t ,
\end{equation}

so that a simulation starting at $t = 0$ starts with the unreduced strength. A parameter with
initial value $v_0$ (`value`) is

\begin{equation}
v(t) = \frac{v_0}{F} ,
\end{equation}

which is the reduction of a cohesion, $c_r = c / F$. With `reduce_tangent = true` the parameter is
an angle and its tangent is reduced,

\begin{equation}
v(t) = \arctan \left( \frac{\tan v_0}{F} \right) ,
\end{equation}

which is the reduction of a friction angle, $\tan\varphi_r = \tan\varphi / F$. Use it for the
friction angle and for the dilation angle, so that $\psi_r \leq \varphi_r$ is kept during the
reduction. Without `reduce_tangent` the angle itself would be divided by $F$, which is not the exact 
definition of the shear strength reduction method.


## Example Input File Syntax

!listing tests/hardening_models/hardening_time.i block=UserObjects

!syntax parameters /UserObjects/SolidMechanicsHardeningTime

!syntax inputs /UserObjects/SolidMechanicsHardeningTime

!syntax children /UserObjects/SolidMechanicsHardeningTime
