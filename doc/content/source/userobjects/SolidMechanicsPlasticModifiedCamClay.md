# SolidMechanicsPlasticModifiedCamClay

!syntax description /UserObjects/SolidMechanicsPlasticModifiedCamClay

## Description

Plastic model of the [Modified Cam Clay model](modified_cam_clay/index.md)
[!citep](roscoe1968generalized, borja1990camclay) for `ComputeMultiPlasticityStress`. This page
uses the MOOSE sign convention, in which stresses and strains are positive in tension: the mean
stress $p = \mathrm{tr}(\sigma)/3$ and the preconsolidation pressure $p_c$ are negative in
compression. $q = \sqrt{3 J_2}$ is the von Mises stress.

### Yield function

The yield surface is an ellipse in the $(p, q)$ plane,

\begin{equation}
F = \frac{q^2}{M^2} + (p - t_s)(p - p_c) ,
\end{equation}

which cuts the $p$ axis at the preconsolidation pressure $p_c < 0$ (`preconsolidation`) and at the
tensile strength $t_s \geq 0$ (`tensile_strength`), and whose top lies on the critical state line of
slope $M$ (`CSL`) through $(t_s, 0)$. With $t_s = 0$ it is the yield function of
[!citet](borja1990camclay). 

The yield function depends on the stress through $p$ and $J_2$ only: the surface is a circle in
the deviatoric plane, and $M$ is the same in triaxial compression and extension.

### Flow rule

The plastic potential is the same ellipse with the slope $M_g$ (`CSL_non_associated`) instead of
$M$,

\begin{equation}
Q = \frac{q^2}{M_g^2} + (p - t_s)(p - p_c) ,
\end{equation}

and the flow is associated when `CSL_non_associated` is not given ($M_g = M$). The plastic
volumetric strain rate is proportional to $\partial Q / \partial p = 2p - p_c - t_s$ whatever
$M_g$: it is a compaction for $p < (p_c + t_s)/2$, a dilation for $p > (p_c + t_s)/2$, and vanishes
at the top of the ellipse, on the critical state line.

With $M_g = \sqrt{3G/K}$, where $G$ and $K$ are the elastic shear and bulk moduli, the plastic
stress correction points to the centre of the ellipse in the $(p, q)$ plane.

### Hardening

The internal parameter is the plastic volumetric strain $\varepsilon_v^p$, which is negative in compaction.
$p_c$ and $t_s$ are hardening models, and are functions of the internal parameter. The hardening law of the Modified Cam Clay
model,

\begin{equation}
p_c = p_{c0} \exp \left( -\frac{\varepsilon_v^p}{\lambda^* - \kappa^*} \right) ,
\end{equation}

is a `SolidMechanicsHardeningExponential` with `value_0` $= p_{c0} < 0$, `value_residual` $= 0$
and `rate` $= 1 / (\lambda^* - \kappa^*)$, where $\lambda^* = \lambda / v_0$ and
$\kappa^* = \kappa / v_0$ are the slopes of the normal compression and unloading-reloading lines
divided by the initial specific volume $v_0$. The yield
surface expands when the clay compacts, shrinks when it dilates, and does not change on the
critical state line.


## Example Input File Syntax

!listing examples/geotechnics/triaxial/MCC/triaxial.i block=UserObjects

!syntax parameters /UserObjects/SolidMechanicsPlasticModifiedCamClay

!syntax inputs /UserObjects/SolidMechanicsPlasticModifiedCamClay

!syntax children /UserObjects/SolidMechanicsPlasticModifiedCamClay

!bibtex bibliography
