# ComputeMultiPlasticityStressInitial

!syntax description /Materials/ComputeMultiPlasticityStressInitial

## Description

`ComputeMultiPlasticityStress` whose stress, elastic strain and plastic strain start from values
given by functions of position, `initial_stress`, `initial_elastic_strain` and
`initial_plastic_strain`, instead of zero. Each takes 9 functions (or constants), in the order xx,
yx, zx, xy, yy, zy, xz, yz, zz, as in `RedbackMechMaterial`.

The initial stress is the old stress of the first step. The return map starts from it, and a
stress-dependent elasticity tensor that reads the old stress, such as
[ComputeHSElasticityTensor](ComputeHSElasticityTensor.md), is evaluated at it in the first step.
No eigenstrain is needed to introduce the initial stress; combining this material with
`ComputeEigenstrainFromInitialStress` would apply the initial stress twice.

The three tensors are independent: the initial elastic strain is not derived from the initial
stress. It only enters the `elastic_strain` output, which is accumulated from it.

The internal parameters of the plastic models start from `initial_internal`, one function (or
constant) per entry of `plastic_models`, in the same order, or from zero if it is not given. An
initial stress outside the yield surfaces of the initial internal parameters is returned to them
in the first step, with plastic strain. For the [Hardening Soil model](hardening_soil/index.md), an
isotropic initial stress lies on the shear surface at $\gamma^p = 0$ and on the cap when `pp0` is
its mean pressure; an anisotropic one, such as a $K_0$ stress, also needs `initial_internal`.

## Example Input File Syntax

!listing tests/hs_standard/cap/oedometer.i block=Materials/stress

!syntax parameters /Materials/ComputeMultiPlasticityStressInitial

!syntax inputs /Materials/ComputeMultiPlasticityStressInitial

!syntax children /Materials/ComputeMultiPlasticityStressInitial
