# Hardening Soil examples: Hostun sand

Three laboratory tests on loose and dense Hostun sand, used by [!citet](plaxis_material_models)
to illustrate the Hardening Soil model and its small-strain extension, are reproduced with the
Redback objects and compared with the reference computations and the test data reproduced there:

- [Drained triaxial compression, Hardening Soil](hostun_triaxial_hs.md);
- [Drained triaxial compression, HSsmall](hostun_triaxial_hssmall.md);
- [Drained cyclic triaxial test, HSsmall](hostun_cyclic.md).

The inputs are in `examples/geotechnics/triaxial/HS-Hostun`, with the digitised reference curves
(`reference.csv`) and the scripts that run the cases and draw the comparisons.

## Material parameters

One parameter set per sand is used for every confining pressure
[!citep](plaxis_material_models).

!table id=tab:hostun_parameters caption=Material parameters of the Hostun sand.
| Parameter | Symbol | Loose | Dense | Unit |
| :- | :- | -: | -: | :- |
| Secant stiffness at 50 % of failure | $E_{50}^{ref}$ | 20 | 37 | MPa |
| Unloading–reloading stiffness | $E_{ur}^{ref}$ | 60 | 90 | MPa |
| Oedometer stiffness | $E_{oed}^{ref}$ | 16 | 29.6 | MPa |
| Reference pressure | $p^{ref}$ | 100 | 100 | kPa |
| Stress-dependency exponent | $m$ | 0.65 | 0.5 | – |
| Unloading–reloading Poisson's ratio | $\nu_{ur}$ | 0.2 | 0.2 | – |
| Cohesion | $c'$ | 0 | 0 | kPa |
| Friction angle | $\varphi'$ | 34 | 41 | ° |
| Dilatancy angle | $\psi$ | 0 | 14 | ° |
| Failure ratio | $R_f$ | 0.9 | 0.9 | – |
| Normally consolidated $K_0$ | $K_0^{nc}$ | 0.44 | 0.34 | – |
| Small-strain shear modulus (HSsmall) | $G_0^{ref}$ | 70 | 112.5 | MPa |
| Threshold shear strain (HSsmall) | $\gamma_{0.7}$ | $10^{-4}$ | $2 \times 10^{-4}$ | – |

The cap parameters are derived from $E_{oed}^{ref}$ and $K_0^{nc}$ by an exact calibration on a
primary oedometer test with the shear surface active (see
[SolidMechanicsPlasticHSCap](SolidMechanicsPlasticHSCap.md)): $M$ = 1.238014 and $K_s/K_c$ =
2.110554 (loose), $M$ = 2.306538 and $K_s/K_c$ = 1.919437 (dense). 

## Common set-up

All tests use one unit cube element, with the axial direction along $z$: rollers on the three
faces through the origin, the confining pressure $\sigma'_3$ on the two lateral faces, and the axial
load on the top face. Stresses and strains are homogeneous, gravity is ignored and the tests are
drained, so total and effective stresses coincide. Small strains are assumed.

The isotropic stress $\sigma'_3$ is the `initial_stress` of the stress material
([ComputeMultiPlasticityStressInitial](ComputeMultiPlasticityStressInitial.md), or
[ComputeHSSmallMultiPlasticityStress](ComputeHSSmallMultiPlasticityStress.md) for HSsmall), and
the strains are counted from that state. It is the old stress of the first step, so the
stress-dependent elasticity tensors are evaluated at it from the start of loading. The sand starts
normally consolidated: the cap passes through the initial stress (`pp0` $= \sigma'_3$) and the
shear hardening parameter starts at zero.

Strains and stresses are reported compression positive, as in the reference figures:
$-\varepsilon_1$ or $\varepsilon_1$ is the axial strain in compression, $q = \sigma'_1 - \sigma'_3$
the deviator, and $\varepsilon_v$ the volumetric strain, positive in dilation.

!bibtex bibliography
