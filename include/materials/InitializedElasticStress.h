#pragma once

#include "ComputeFiniteStrainElasticStress.h"
#include "InitialMaterialTensor.h"

/** MOOSE incremental elasticity with imported history on original or updated reference meshes. */
class InitializedElasticStress : public ComputeFiniteStrainElasticStress
{
public:
  static InputParameters validParams();
  InitializedElasticStress(const InputParameters & parameters);
  void initQpStatefulProperties() override;

protected:
  void computeQpStress() override;
  const InitialMaterialTensor _initial_stress_tensor;
  const InitialMaterialTensor _initial_elastic_tensor;
  const Real _state_tolerance;
  const MaterialProperty<RankTwoTensor> & _mechanical_strain_old;
};
