#pragma once
#include "ComputeFiniteStrain.h"
#include "InitialMaterialTensor.h"

/** Corotational finite-strain history on an updated PFEM reference mesh. */
class InitializedFiniteStrain : public ComputeFiniteStrain
{
public:
  static InputParameters validParams();
  InitializedFiniteStrain(const InputParameters & parameters);
  void computeProperties() override;
protected:
  void initQpStatefulProperties() override;
  const InitialMaterialTensor _initial_total;
  const Real _state_tolerance;
};
