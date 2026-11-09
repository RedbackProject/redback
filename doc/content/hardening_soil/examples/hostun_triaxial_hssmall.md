# Drained triaxial compression, HSsmall

Drained triaxial compression of loose and dense Hostun sand at $\sigma'_3$ = 100, 300 and 600 kPa
with the HSsmall model, compared with Figures 17-17 and 17-18 of [!citet](plaxis_material_models):
the reference HSsmall computation and the tests reproduced there. The comparison focuses on the
secant shear modulus at small strains, $G_{sec} = q / [2(\varepsilon_1 - \varepsilon_3)]$. The
parameters and the set-up are given in [Hostun sand examples](hardening_soil/examples/index.md).

## Model and load case

- Plastic models: [SolidMechanicsPlasticHSShear](SolidMechanicsPlasticHSShear.md) and
  [SolidMechanicsPlasticHSCap](SolidMechanicsPlasticHSCap.md), in
  [ComputeHSSmallMultiPlasticityStress](ComputeHSSmallMultiPlasticityStress.md) (accelerated
  hardening $h_i$).
- Elasticity: [ComputeHSSmallElasticityTensor](ComputeHSSmallElasticityTensor.md).
- Load case: as for the [Hardening Soil triaxial test](hostun_triaxial_hs.md), at 100, 300 and
  600 kPa.

The inputs `triaxial_hssmall_loose.i` and `triaxial_hssmall_dense.i` differ from the Hardening
Soil inputs only by their materials:

!listing examples/geotechnics/triaxial/HS-Hostun/triaxial_hssmall_loose.i block=Materials

They run at 300 kPa; the other pressures are set on the command line, and the output file is
named after the pressure:

```
redback-opt -i triaxial_hssmall_loose.i sigma3=100e3
```

`plot_hssmall.py` draws the figure from the six runs. 

## Results

!media media/hardening_soil/hostun_triaxial_hssmall.png id=fig:hostun_hssmall style=width:90%;margin-left:auto;margin-right:auto; caption=HSsmall, drained triaxial compression at 100, 300 and 600 kPa: stress ratio against axial strain (left), secant shear modulus against $\varepsilon_1 - \varepsilon_3$ (right). The dense sand at 100 kPa stops at $\varepsilon_1$ = 4.8 %.


!bibtex bibliography
