#pragma once

#include "NonlocalDamage.h"
#include "InitialMaterialTensor.h"

/** MOOSE radial-average damage with independently imported nonlocal history. */
class InitializedNonlocalDamage : public NonlocalDamage
{
public:
  static InputParameters validParams();
  InitializedNonlocalDamage(const InputParameters & parameters);
  void initQpStatefulProperties() override;

protected:
  const Function & _initial_damage;
};
