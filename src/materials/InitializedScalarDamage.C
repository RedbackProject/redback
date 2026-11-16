#include "InitializedScalarDamage.h"
#include <algorithm>
#include <cmath>

registerMooseObject("RedbackApp", InitializedScalarDamage);

InputParameters
InitializedScalarDamage::validParams()
{
  InputParameters params = ScalarDamageBase::validParams();
  params.addClassDescription("MOOSE scalar damage with imported history and irreversible prescribed "
                            "evolution. Usable wherever a non-AD DamageBase is accepted.");
  params.addParam<FunctionName>("initial_damage", "0", "Initial damage function, including element-mapped CSV.");
  params.addCoupledVar("prescribed_damage", 0.0,
                      "Optional damage driver in [0,1]; maximum with old damage prevents healing. "
                      "Use auxiliary variables or staggered coupling; no damage off-diagonal tangent.");
  return params;
}

InitializedScalarDamage::InitializedScalarDamage(const InputParameters & parameters)
  : ScalarDamageBase(parameters),
    _initial_damage(getFunction("initial_damage")),
    _prescribed_damage(coupledValue("prescribed_damage"))
{
  // Import has one damage history level. A lagged damage model would require
  // independent older damage to reproduce the first resumed stress exactly.
  if (_use_old_damage)
    paramError("use_old_damage", "History import requires use_old_damage=false.");
}

Real
InitializedScalarDamage::checkedDamage(Real value) const
{
  if (!std::isfinite(value) || value < 0 || value > 1)
    mooseError("Damage must be finite and in [0,1].");
  return value;
}

void
InitializedScalarDamage::initQpStatefulProperties()
{
  ScalarDamageBase::initQpStatefulProperties();
  _damage_index[_qp] = checkedDamage(
      InitialMaterialTensor::value(_initial_damage, _t, _q_point[_qp], *_current_elem));
  if (_damage_index[_qp] > _maximum_damage)
    paramError("initial_damage", "Imported damage exceeds maximum_damage.");
}

void
InitializedScalarDamage::updateQpDamageIndex()
{
  _damage_index[_qp] = std::max(_damage_index_old[_qp], checkedDamage(_prescribed_damage[_qp]));
}
