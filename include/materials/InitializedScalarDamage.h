#pragma once

#include "ScalarDamageBase.h"
#include "InitialMaterialTensor.h"

/** MOOSE scalar damage with importable history and optional prescribed evolution. */
class InitializedScalarDamage : public ScalarDamageBase
{
public:
  static InputParameters validParams();
  InitializedScalarDamage(const InputParameters & parameters);
  void initQpStatefulProperties() override;

protected:
  void updateQpDamageIndex() override;
  Real checkedDamage(Real value) const;
  const Function & _initial_damage;
  const VariableValue & _prescribed_damage;
};
