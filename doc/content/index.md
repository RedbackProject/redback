!config navigation breadcrumbs=False scrollspy=False

# Redback

Redback (Rock mEchanics with Dissipative feedBACKs) is a MOOSE application for coupled
thermo-hydro-mechanical-chemical processes in geomaterials. The theory of the original application
is in `doc/theory/theory.pdf`.

## Geotechnical constitutive models

- [Hardening Soil model](hardening_soil/index.md): the Hardening Soil model and its small-strain
  extension (HSsmall), for `ComputeMultiPlasticityStress`.
- [Modified Cam Clay model](modified_cam_clay/index.md): critical state model for clays, for
  `ComputeMultiPlasticityStress`.

## Geotechnical analyses

- [Shear strength reduction](shear_strength_reduction/index.md): factor of safety of a slope by
  reduction of the Mohr-Coulomb strength, with `SolidMechanicsHardeningTime`.
- [Particle Finite Element Method](pfem/index.md): large-deformation analyses, such as the
  collapse of a soil column, by remeshing the particles of the soil at every step and transferring
  the state to the new mesh.

## Hardening models

Hardening models for the strength parameters of the plastic models of
`ComputeMultiPlasticityStress`, in addition to those of the MOOSE solid mechanics module:

- [SolidMechanicsHardeningTime](SolidMechanicsHardeningTime.md): parameter divided by the strength
  reduction factor $F = 1 + t$, for the shear strength reduction method;
- [SolidMechanicsHardeningLinear](SolidMechanicsHardeningLinear.md): parameter varying linearly
  with the internal parameter between an initial and a residual value.
