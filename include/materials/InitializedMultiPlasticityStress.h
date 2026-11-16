#pragma once

#include "ComputeMultiPlasticityStress.h"
#include "InitialMaterialTensor.h"

/** Imports MOOSE multi-plasticity state without changing MOOSE's rate-independent stress update. */
class InitializedMultiPlasticityStress : public ComputeMultiPlasticityStress
{
public:
  static InputParameters validParams();
  InitializedMultiPlasticityStress(const InputParameters & parameters);

protected:
  void initQpStatefulProperties() override;
  void computeQpStress() override;

  /// Initial tensors evaluated at the simulation start time in the original reference mesh.
  const InitialMaterialTensor _initial_stress_tensor;
  const InitialMaterialTensor _initial_elastic_tensor;
  const InitialMaterialTensor _initial_plastic_tensor;
  /// Accumulated equivalent plastic strain, independent of the final plastic strain tensor.
  const Function & _initial_eqv;
  std::vector<const Function *> _initial_internal;
  const bool _single_j2;
  /// Relative and absolute tolerances for imported constitutive state consistency.
  const Real _state_tolerance;
  const MaterialProperty<RankTwoTensor> & _mechanical_strain_old;
};
