# ComputeHSSmallElasticityTensor

!syntax description /Materials/ComputeHSSmallElasticityTensor

## Description

Elasticity of the HSsmall model [!citep](benz2007small, plaxis_material_models): the
[Hardening Soil](hardening_soil/index.md) elasticity with a shear modulus that starts at the
small-strain value $G_0$ and degrades with the shear strain since the last load reversal. It
extends [ComputeHSElasticityTensor](ComputeHSElasticityTensor.md): same stress dependence
(previous step) and same constant $\nu_{ur}$.

### Degradation curve

The shear stress–strain curve follows [!citet](hardin1972shear) in the form of
[!citet](santos2001reference),

\begin{equation}
\tau = \frac{G_0\,\gamma}{1 + a\,\gamma/\gamma_r}, \qquad a = 0.385 , \qquad \gamma_r = \kappa\,\gamma_{0.7} ,
\end{equation}

where $\gamma_{0.7}$ is the threshold shear strain (`gamma_07`) and $\kappa$ the Masing factor
(`masing_factor`, 2 by default: the unloading–reloading curve is used throughout loading
[!citep](benz2007small)). The secant modulus is $G_s = \tau/\gamma = G_0/(1 + a\,\gamma/\gamma_r)$.
The tangent modulus is bounded from below by the unloading–reloading
modulus $G_{ur} = E_{ur}/[2(1+\nu_{ur})]$, beyond the cut-off strain
$\gamma_c = \gamma_r/a\,(\sqrt{G_0/G_{ur}} - 1)$. $G_0$ has the stress dependence of $E_{ur}$.

The code never evaluates this curve from the stress tensor: it only gives the shear modulus of a
step, as described in Modulus of a step below.

Compared with the Hardening Soil elasticity, whose shear modulus is $G_{ur}$ at all strains, the
material is stiffer at small strains and dissipates energy in unloading–reloading cycles
([!ref](fig:hs_small_strain_stiffness)).

!media media/hardening_soil/hs_small_strain_stiffness.png id=fig:hs_small_strain_stiffness style=width:90%;margin-left:auto;margin-right:auto; caption=(a) Secant shear modulus against the shear strain: HSsmall degrades from $G_0$ to $G_{ur}$, HS stays at $G_{ur}$. (b) Unloading–reloading cycle: HSsmall follows a hysteresis loop (Masing rule), HS a straight line.

### Strain history

The stiffness depends on the shear strain accumulated since the last load reversal, not on the
total strain: on unloading, the soil is stiff again. For general 3D paths, the reversals and the
accumulated strain are tracked with the strain history tensor $\mathbf H$ of
[!citet](benz2007small), the deviatoric strain accumulated since the last reversal.

Each step updates $\mathbf H$ with the deviatoric part $\Delta\mathbf e$ of the strain increment.
The strain increment is the material property `strain_increment` of the strain calculator, which
requires `incremental = true`.

1. Reversal check. In the principal frame of $\Delta\mathbf e$, with eigenvalues $\Delta e_k$ and
   unit directions $\mathbf n_k$, direction $k$ reverses when the increment strains it against the
   history: $\Delta e_k \, (\mathbf n_k \cdot \mathbf H_n \mathbf n_k) < 0$.
2. Reset. The history is erased in the reversed directions,
   $\mathbf H_0 = \mathbf P \mathbf H_n \mathbf P$, with
   $\mathbf P = \sum_{k \text{ not reversed}} \mathbf n_k \otimes \mathbf n_k$.
3. Update. $\mathbf H_{n+1} = \mathbf H_0 + \Delta\mathbf e$.

The scalar shear strain is the projection of the history on the direction of the increment,

\begin{equation}
\gamma_{hist} = \sqrt3 \, \frac{\lVert \mathbf H \, \Delta\mathbf e \rVert}{\lVert \Delta\mathbf e \rVert} ,
\end{equation}

evaluated with $\mathbf H_0$ before the increment and with $\mathbf H_{n+1}$ after it. The factor
$\sqrt3$ makes $\gamma_{hist} = \varepsilon_1 - \varepsilon_3$ in a triaxial test.

In a triaxial cycle, $\gamma_{hist}$ grows during loading. When the axial strain increment changes
sign, every principal direction reverses, the history is erased and $\gamma_{hist}$ restarts from
zero: the unloading branch starts again with the stiffness $G_0$, as in panel (b) of
[!ref](fig:hs_small_strain_stiffness).

Two tolerances guard the reversal check. Components of $\Delta\mathbf e$ below
$10^{-8} \lVert \Delta\mathbf e \rVert$ are round-off, for instance out of plane in simple shear,
and are not tested. An increment below $10^{-10} \gamma_r$ has no reliable direction and leaves the
history unchanged.

### Modulus of a step

The shear modulus of a step is the secant of $\tau(\gamma)$ over the shear strain increment,

\begin{equation}
G = \frac{\tau(g_1) - \tau(g_0)}{g_1 - g_0} ,
\end{equation}

with $g_0$ and $g_1$ the values of $\gamma_{hist}$ before and after the increment. For proportional
loading the stress then follows $\tau(\gamma)$ exactly, whatever the step size.

### Stiffness multiplier

The material also stores the small-strain stiffness multiplier of Benz, $G_m = G_{min}/G_{ur}$,
with $G_{min}$ the smallest modulus of a step ever reached on the virgin curve ($\gamma_r =
\gamma_{0.7}$). It starts at $G_0/G_{ur}$ and reaches 1 at the cut-off strain of the virgin curve.
It is used by [ComputeHSSmallMultiPlasticityStress](ComputeHSSmallMultiPlasticityStress.md).


## Example Input File Syntax

!listing tests/hs_small/elasticity/hss_triax_monotonic.i block=Materials/elasticity

!syntax parameters /Materials/ComputeHSSmallElasticityTensor

!syntax inputs /Materials/ComputeHSSmallElasticityTensor

!syntax children /Materials/ComputeHSSmallElasticityTensor

!bibtex bibliography
