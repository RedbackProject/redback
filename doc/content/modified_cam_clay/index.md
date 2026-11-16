# Modified Cam Clay model

Redback implements the Modified Cam Clay model of [!citet](roscoe1968generalized) as a plastic
model for `ComputeMultiPlasticityStress`,
[SolidMechanicsPlasticModifiedCamClay](SolidMechanicsPlasticModifiedCamClay.md). This page
presents the ideas of the model and illustrates them with an isotropic compression test and with
drained triaxial tests on clays of different overconsolidation ratios. Stresses and strains are
positive in compression on this page, as usual in soil mechanics; the input files use the MOOSE
convention, positive in tension.

## Model

The model is written with the effective mean pressure $p'$, the deviatoric stress $q$ and the
specific volume $v$ of the clay [!citep](wood1990soil). It combines three ideas.

Compression. In isotropic compression a clay that has never been loaded before follows the normal
compression line, $v = N - \lambda \ln p'$. When it is unloaded and reloaded it follows a stiffer
line of slope $\kappa$, and it joins the normal compression line again at the largest pressure it
has known, the preconsolidation pressure $p'_c$. The overconsolidation ratio is
$\mathrm{OCR} = p'_c / p'$. The volume change along the unloading-reloading line is elastic: it is
recovered on unloading. Along the normal compression line the specific volume decreases by
$\lambda\, \mathrm d (\ln p')$, of which only the part $\kappa\, \mathrm d (\ln p')$ is recovered on
unloading; the remaining part $(\lambda - \kappa)\, \mathrm d (\ln p')$ is plastic
([!ref](fig:mcc_compression)).

!media media/modified_cam_clay/mcc_compression.png id=fig:mcc_compression style=width:60%;margin-left:auto;margin-right:auto; caption=Compression lines. Loading from A to B on the normal compression line reduces the specific volume by $\lambda \ln(p'_2/p'_1)$. Unloading from B back to $p'_1$ on the unloading-reloading line recovers only $\kappa \ln(p'_2/p'_1)$: the clay ends at C, denser than at A, with $p'_c = p'_2$ and $\mathrm{OCR} = p'_2/p'_1$.

Yield surface. $p'_c$ is the size of the elastic domain, which is bounded in the $(p', q)$ plane by
the ellipse

\begin{equation}
\frac{q^2}{M^2} + p' (p' - p'_c) = 0
\end{equation}

through the origin and $p'_c$. The plastic flow is normal to it ([!ref](fig:mcc_yield_surface)).

!media media/modified_cam_clay/mcc_yield_surface.png id=fig:mcc_yield_surface style=width:60%;margin-left:auto;margin-right:auto; caption=Yield surface. Stress states inside the ellipse are elastic. On the ellipse the plastic strain increment, plotted with its volumetric component $\mathrm d \varepsilon_v^p$ along $p'$ and its deviatoric component $\mathrm d \varepsilon_q^p$ along $q$, is normal to it.

Critical state. The top of the ellipse is on the critical state line $q = M p'$. There the plastic
flow has no volumetric component: the clay is sheared at constant stress and constant volume. The
line divides the ellipse in two sides ([!ref](fig:mcc_critical_state)).

- On the loose side, $p' > p'_c / 2$, the plastic flow compacts the clay. The compaction increases
  $p'_c$: the ellipse expands and the clay hardens.
- On the dense side, $p' < p'_c / 2$, the plastic flow dilates the clay. The dilation decreases
  $p'_c$: the ellipse shrinks and the clay softens.

!media media/modified_cam_clay/mcc_critical_state.png id=fig:mcc_critical_state style=width:60%;margin-left:auto;margin-right:auto; caption=Critical state. The critical state line through the top of the ellipse divides it in a dense side, where the plastic flow dilates the clay and the ellipse shrinks (blue, dashed), and a loose side, where it compacts the clay and the ellipse expands (orange, dashed). At the top the plastic flow is purely deviatoric.

Loose and dense are measured against the critical state. A clay is loose when its specific volume
is larger than the critical state volume at the same mean effective stress $p'$, and dense when it
is smaller. With the compression lines of [!ref](fig:mcc_compression), the difference between the
two volumes is $(\lambda - \kappa) \ln (2 p' / p'_c)$: the clay is loose for $p' > p'_c / 2$ and
dense for $p' < p'_c / 2$, which are the two sides of the ellipse. The two sides are also called
the wet and dry sides in the critical state literature [!citep](wood1990soil), because a saturated
clay that is looser than critical holds more water and a denser one less.

The hardening law follows from the two compression lines: the plastic volumetric strain
$\varepsilon_v^p$ changes the preconsolidation pressure by

\begin{equation}
\frac{\mathrm d p'_c}{p'_c} = \frac{v}{\lambda - \kappa}\, \mathrm d \varepsilon_v^p .
\end{equation}

Redback works with strains instead of the specific volume, and uses the modified indices
$\lambda^* = \lambda / v_0$ and $\kappa^* = \kappa / v_0$, the slopes of the two lines in the plane
of the volumetric strain and $\ln p'$, where $v_0$ is the initial specific volume. The hardening
law is then $\mathrm d p'_c / p'_c = \mathrm d \varepsilon_v^p / (\lambda^* - \kappa^*)$ and the
elastic bulk modulus is $K = p' / \kappa^*$.

### Implementation

| Object | Role |
| :- | :- |
| [SolidMechanicsPlasticModifiedCamClay](SolidMechanicsPlasticModifiedCamClay.md) | yield ellipse, flow rule, plastic volumetric strain as internal parameter |
| `SolidMechanicsHardeningExponential` | hardening law $p'_c(\varepsilon_v^p)$, with the rate $1 / (\lambda^* - \kappa^*)$ |
| [ComputeCamClayElasticityTensor](ComputeCamClayElasticityTensor.md) | elasticity, $K = p' / \kappa^*$ and constant Poisson's ratio |
| [ComputeMultiPlasticityStressInitial](ComputeMultiPlasticityStressInitial.md) | return map, from an initial stress |

The bulk modulus is evaluated at the stress of the previous step, so the elastic strains depend
slightly on the size of the steps.

## Examples

The inputs are in `examples/geotechnics/triaxial/MCC`: `isotropic.i` for the isotropic compression
and `triaxial.i` for the triaxial tests. `run.py` runs the four triaxial tests and `plot.py` draws
the figures. All tests use one unit cube element, whose initial pressure $p'_0$ is the
`initial_stress` of the stress material.

!table id=tab:mcc_parameters caption=Parameters of the clay.
| Parameter | Symbol | Value | Unit |
| :- | :- | -: | :- |
| Slope of the critical state line | $M$ | 1.0 | – |
| Modified compression index | $\lambda^*$ | 0.1 | – |
| Modified swelling index | $\kappa^*$ | 0.02 | – |
| Initial preconsolidation pressure | $p'_{c0}$ | 200 | kPa |
| Poisson's ratio | $\nu'$ | 0.3 | – |

$\lambda^*$ and $\kappa^*$ correspond to $\lambda$ = 0.2 and $\kappa$ = 0.04 for an initial
specific volume $v_0$ = 2. The hardening rate is $1 / (\lambda^* - \kappa^*)$ = 12.5.

!listing examples/geotechnics/triaxial/MCC/triaxial.i block=UserObjects Materials

### Isotropic compression

A sample at $p'_0$ = 50 kPa (OCR = 4) is compressed to 400 kPa, unloaded to 100 kPa and
recompressed to 800 kPa, in 600 steps.

!media media/modified_cam_clay/mcc_isotropic.png id=fig:mcc_isotropic style=width:55%;margin-left:auto;margin-right:auto; caption=Isotropic compression, unloading and reloading, with the strains predicted from $\kappa^*$ and $\lambda^*$ at the ends of each branch.

- Up to $p'_{c0}$ = 200 kPa the response is elastic, a line of slope $\kappa^*$ in the logarithm
  of the pressure.
- Beyond it the clay yields and follows the normal compression line of slope $\lambda^*$, and the
  preconsolidation pressure follows the pressure.
- Unloading and reloading follow a line of slope $\kappa^*$ up to the new preconsolidation
  pressure of 400 kPa, where the normal compression line is joined again.

### Triaxial tests

Four samples have been isotropically consolidated to $p'_{c0}$ = 200 kPa and unloaded to
$p'_0$ = 200, 133, 100 and 40 kPa: OCR = 1, 1.5, 2 and 5. Each sample is compressed axially to an
axial strain of 30 % in 400 steps, drained: the radial stress is kept at $p'_0$, so that the stress
path is the line $\mathrm d q = 3\, \mathrm d p'$ and the volume changes.

The critical state reached by each test is known in closed form, which gives a check of the
computation: the stress path meets the critical state line at $p'_f = 3 p'_0 / (3 - M)$,
$q_f = M p'_f$.

!media media/modified_cam_clay/mcc_drained.png id=fig:mcc_drained style=width:100%; caption=Drained triaxial compression. Left: stress paths, with the dense side shaded, the initial yield surface, the yield surface at the end of each test and the predicted critical states. Middle: deviatoric stress, with the predicted critical state values. Right: volumetric strain.

- The stress path is elastic up to the initial ellipse.
- For OCR = 1, 1.5 and 2 the path meets the ellipse on the loose side. The clay compacts and
  hardens: the ellipse expands and $q$ increases monotonically towards the critical state.
- For OCR = 5 the path meets the ellipse on the dense side, above the critical state line, at
  $q$ = 96 kPa. This is a peak: the clay dilates and softens, and $q$ decreases towards the
  critical state value of 60 kPa.

!bibtex bibliography
