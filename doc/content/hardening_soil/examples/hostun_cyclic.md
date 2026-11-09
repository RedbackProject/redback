# Drained cyclic triaxial test, HSsmall

Drained cyclic triaxial test on dense Hostun sand with the HSsmall model, compared with Figure
17-19 of [!citet](plaxis_material_models): the reference HSsmall computation and the test of
Rivera and Bard reproduced there. The parameters (dense sand) and the set-up are given in
[Hostun sand examples](hardening_soil/examples/index.md).

## Model and load case

- Plastic models: [SolidMechanicsPlasticHSShear](SolidMechanicsPlasticHSShear.md) and
  [SolidMechanicsPlasticHSCap](SolidMechanicsPlasticHSCap.md), in
  [ComputeHSSmallMultiPlasticityStress](ComputeHSSmallMultiPlasticityStress.md).
- Elasticity: [ComputeHSSmallElasticityTensor](ComputeHSSmallElasticityTensor.md).
- Confining pressure $\sigma'_3$ = 300 kPa, kept constant. The pressure is not given with the test;
  100 kPa is excluded because $q$ = −100 kPa would then exceed the Mohr–Coulomb strength in
  extension (−79 kPa).
- Stress control of the deviator $q = \sigma'_1 - \sigma'_3$: 0 → +100 → −100 → +100 kPa (the
  cycle of the test), then a second cycle −100 → +100 kPa. Each leg takes one time unit, in 100
  steps.

!listing examples/geotechnics/triaxial/HS-Hostun/cyclic.i block=Functions UserObjects Materials

The variant without $h_i$ changes the stress material on the command line:

```
redback-opt -i cyclic.i Materials/stress/type=ComputeMultiPlasticityStressInitial
```

## Results


!media media/hardening_soil/hostun_cyclic.png id=fig:hostun_cyclic style=width:80%;margin-left:auto;margin-right:auto; caption=Cyclic triaxial test on dense sand at 300 kPa, first cycle; test and reference strains $\times$ 1.2. The virgin loading of the reference computation coincides with the test.


- Without $h_i$ the virgin loading is 1.6 times too soft and the whole loop is shifted, while its
  unloading and reloading branches are unchanged: the stiffness multiplier $G_m$ reaches 1 before
  the first reversal, so $h_i$ only acts in virgin loading.


!bibtex bibliography
