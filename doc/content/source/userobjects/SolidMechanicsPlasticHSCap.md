# SolidMechanicsPlasticHSCap

!syntax description /UserObjects/SolidMechanicsPlasticHSCap

## Description

Cap surface of the [Hardening Soil model](hardening_soil/index.md)
[!citep](schanz1999hardening, plaxis_material_models): it closes the elastic domain on the
hydrostatic axis and produces the plastic volumetric strain of isotropic and oedometric
compression. It is combined with [SolidMechanicsPlasticHSShear](SolidMechanicsPlasticHSShear.md) to create 
the full hardening soil model.

### Yield function

The cap is an ellipse in the plane of the mean pressure $p$
(compression positive) and a deviatoric measure $\tilde q$, with the shape of the Mohr–Coulomb
hexagon in the deviatoric plane. Redback writes it in stress units, as the equivalent isotropic
pressure minus the preconsolidation pressure $p_p$:

\begin{equation}
F = \sqrt{\frac{\tilde q^2}{M^2} + p^2} - p_p , \qquad
\tilde q = -\sigma_1 - (a - 1)\sigma_2 + a\,\sigma_3 , \qquad a = \frac{3 + \sin\varphi}{3 - \sin\varphi} .
\end{equation}

$\tilde q = q$ in triaxial compression and $a\,q$ in triaxial extension. As for the shear surface,
$\sigma_1$ and $\sigma_3$ are replaced by smooth approximations of the extreme principal stresses,
so that the cap is smooth across the triaxial edges. For $p < 0$ the ellipse is continued by the
cylinder $\tilde q = M p_p$.

!media media/hardening_soil/hs_cap.png id=fig:hs_cap style=width:85%;margin-left:auto;margin-right:auto; caption=(a) The cap in the $(p', \tilde q)$ plane, with the associated plastic flow normal to it. (b) Its section at constant $p'$: the shape of the Mohr–Coulomb hexagon, with $\tilde q = q$ in triaxial compression and $a\,q$ in triaxial extension, against the circle $q$ = const.

### Flow rule

The flow is associated. Its direction is normalised so that its trace is $-1$: the plastic
multiplier is the increment of the volumetric cap strain $\varepsilon_{vc}$ (compression
positive).

### Hardening

The internal parameter is the plastic volumetric strain of the cap $\varepsilon_{vc}$, and the
size of the cap is the preconsolidation pressure $p_p$, the largest equivalent isotropic pressure
reached so far. The hardening law relates the two; it follows from an isotropic compression test
[!citep](plaxis_material_models).

In isotropic compression the soil has two bulk moduli: $K_c$ on the primary loading curve, when
the pressure exceeds anything reached before, and the stiffer $K_s$ in unloading and reloading,
which is purely elastic. Both follow the stress-dependent stiffness law
[!eqref](hardening_soil/index.md#eq:hs_stress_level) with the same power $m$, with the mean
pressure $p$ in place of $\sigma'_3$,

\begin{equation}
K = K^{ref} \left( \frac{c \cos\varphi + p \sin\varphi}{c \cos\varphi + p^{ref} \sin\varphi}
\right)^m , \qquad K_s^{ref} = \frac{E_{ur}^{ref}}{3(1 - 2\nu_{ur})} ,
\end{equation}

so their ratio $K_s/K_c$ is constant. On the primary curve a pressure increment $\mathrm d p$
gives the total volumetric strain $\mathrm d p / K_c$, of which $\mathrm d p / K_s$ is elastic.
The difference is plastic, and since the stress then lies on the cap ($p = p_p$), it is the
hardening law

\begin{equation}
\mathrm d\varepsilon_{vc} = \left( \frac{1}{K_c} - \frac{1}{K_s} \right) \mathrm d p_p
= \left( \frac{K_s}{K_c} - 1 \right) \frac{1}{K_s^{ref}}
\left( \frac{c \cos\varphi + p_p \sin\varphi}{c \cos\varphi + p^{ref} \sin\varphi} \right)^{-m}
\mathrm d p_p .
\end{equation}

$K_s/K_c = 1$ gives no plastic compaction; the larger $K_s/K_c$, the softer the soil in primary
compression ([!ref](fig:hs_isotropic_compression)).

!media media/hardening_soil/hs_isotropic_compression.png id=fig:hs_isotropic_compression style=width:65%;margin-left:auto;margin-right:auto; caption=Isotropic compression. On primary loading the stress stays on the cap and the strain is plastic and elastic (bulk modulus $K_c$); unloading and reloading below $p_p$ are elastic ($K_s$). Unloading to $p' = 0$ would leave the plastic strain $\varepsilon_{vc}$. The law is integrated in closed form from $p_p$ = `pp0` at $\varepsilon_{vc} = 0$,
so that $p_p(\varepsilon_{vc})$ is exact. $\varepsilon_{vc}$ starts at zero, so that $p_p$ = `pp0`
(default $10^{-2} p^{ref}$) everywhere, or from `initial_internal` of
[ComputeMultiPlasticityStressInitial](ComputeMultiPlasticityStressInitial.md). A normally
consolidated initial stress $\sigma_0$ lies on the cap when `pp0` is its equivalent pressure
$p_{eq} = \sqrt{\tilde q^2/M^2 + p^2}$, the mean pressure for an isotropic $\sigma_0$.
With [ComputeHSSmallMultiPlasticityStress](ComputeHSSmallMultiPlasticityStress.md) the increment
of $\varepsilon_{vc}$ is multiplied by the HSsmall factor $h_i$.

### Calibration

$M$ and $K_s/K_c$ are not input directly but derived from $K_0^{nc}$ and $E_{oed}^{ref}$ with a
primary oedometer test in which the shear surface is also active [!citep](plaxis_material_models).
The stress then follows the $K_0^{nc}$ path and pushes the cap ahead of it
([!ref](fig:hs_oedometer)).

!media media/hardening_soil/hs_oedometer.png id=fig:hs_oedometer style=width:85%;margin-left:auto;margin-right:auto; caption=Primary oedometer test. (a) The $K_0^{nc}$ stress path pushes successive caps. (b) Axial stress against axial strain, with the tangent modulus $E_{oed}^{ref}$ at $\sigma'_1 = p^{ref}$.

### Limitations

- The shear and cap hardening are uncoupled [!citep](plaxis_material_models).
- An overconsolidated initial state (OCR or POP) is not available: the initial preconsolidation is
  that of the initial stress, or `pp0`.
- The corner with the shear surface needs `deactivation_scheme = safe` in
  `ComputeMultiPlasticityStress`.

## Example Input File Syntax

!listing tests/hs_standard/cap/ctc.i block=UserObjects/cap

!syntax parameters /UserObjects/SolidMechanicsPlasticHSCap

!syntax inputs /UserObjects/SolidMechanicsPlasticHSCap

!syntax children /UserObjects/SolidMechanicsPlasticHSCap

!bibtex bibliography
