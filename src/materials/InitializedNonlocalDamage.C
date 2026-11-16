#include "InitializedNonlocalDamage.h"
#include <cmath>

registerMooseObject("RedbackApp", InitializedNonlocalDamage);

InputParameters
InitializedNonlocalDamage::validParams()
{
  auto params = NonlocalDamage::validParams();
  params.addClassDescription("MOOSE NonlocalDamage/RadialAverage with imported nonlocal damage "
                            "history. Restore the local damage model's history separately.");
  params.addParam<FunctionName>("initial_damage", "0", "Imported nonlocal damage function.");
  return params;
}

InitializedNonlocalDamage::InitializedNonlocalDamage(const InputParameters & parameters)
  : NonlocalDamage(parameters), _initial_damage(getFunction("initial_damage"))
{
  if (_use_old_damage)
    paramError("use_old_damage", "History import requires use_old_damage=false.");
}

void
InitializedNonlocalDamage::initQpStatefulProperties()
{
  NonlocalDamage::initQpStatefulProperties();
  const Real damage = InitialMaterialTensor::value(_initial_damage, _t, _q_point[_qp], *_current_elem);
  if (!std::isfinite(damage) || damage < 0 || damage > _maximum_damage)
    paramError("initial_damage", "Nonlocal damage must be finite and in [0, maximum_damage].");
  _damage_index[_qp] = damage;
}
