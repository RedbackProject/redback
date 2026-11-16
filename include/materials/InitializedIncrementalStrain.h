#pragma once

#include "ComputeIncrementalStrain.h"
#include "InitialMaterialTensor.h"

/** Restores small-strain history on the original mesh with restored displacement ICs. */
class InitializedIncrementalStrain : public ComputeIncrementalStrain
{
public:
  static InputParameters validParams();
  InitializedIncrementalStrain(const InputParameters & parameters);

protected:
  void initQpStatefulProperties() override;
  void computeTotalStrainIncrement(RankTwoTensor & increment) override;

  const InitialMaterialTensor _initial_total;
  const Real _state_tolerance;
  const bool _reset_reference;
};
