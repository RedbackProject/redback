# Drained triaxial compression, Hardening Soil

Drained triaxial compression of loose and dense Hostun sand at $\sigma'_3$ = 300 kPa with the
Hardening Soil model, compared with Figures 17-7 to 17-10 of [!citet](plaxis_material_models):
the reference computation and three tests by J. Desrues. The parameters and the set-up are given
in [Hostun sand examples](hardening_soil/examples/index.md).

## Model and load case

- Plastic models: [SolidMechanicsPlasticHSShear](SolidMechanicsPlasticHSShear.md) and
  [SolidMechanicsPlasticHSCap](SolidMechanicsPlasticHSCap.md) in
  [ComputeMultiPlasticityStressInitial](ComputeMultiPlasticityStressInitial.md).
- Elasticity: [ComputeHSElasticityTensor](ComputeHSElasticityTensor.md).
- Confining pressure $\sigma'_3$ = 300 kPa, kept constant (also run at 100 and 600 kPa).
- Axial compression under displacement control up to $-\varepsilon_1$ = 15 % (results shown to
  10 %) in 600 steps.

!listing examples/geotechnics/triaxial/HS-Hostun/triaxial_loose.i block=UserObjects Materials

The dense sand input, `triaxial_dense.i`, differs only by its parameters. `plot.py` draws both
tests against the reference curves.

## Results

!media media/hardening_soil/hostun_triaxial_hs.png id=fig:hostun_hs style=width:90%;margin-left:auto;margin-right:auto; caption=Drained triaxial compression at 300 kPa, loose (top) and dense (bottom) sand: deviator and volumetric strain against axial strain.


- The dense tests peak and soften, and dilate more: the Hardening Soil model does not reproduce
  this.

!bibtex bibliography
