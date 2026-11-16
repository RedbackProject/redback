#include "RedbackDamageStress.h"
#include <limits>

registerMooseObject("RedbackApp", RedbackDamageStress);

InputParameters
RedbackDamageStress::validParams()
{
  InputParameters params = Material::validParams();
  params.addClassDescription("Optional MOOSE DamageBase model applied to an independent effective "
                            "stress and tangent. Compatible with elastic and plastic stress models.");
  params.addParam<std::string>("base_name", "", "Nominal mechanics property prefix.");
  params.addRequiredParam<std::string>("effective_base_name", "Effective mechanics property prefix.");
  params.addParam<MaterialName>("damage_model", "Optional MOOSE DamageBase material; omit for no damage.");
  params.set<bool>("use_displaced_mesh") = false;
  return params;
}

RedbackDamageStress::RedbackDamageStress(const InputParameters & parameters)
  : Material(parameters),
    _base_name(getParam<std::string>("base_name").empty() ? "" : getParam<std::string>("base_name") + "_"),
    _effective_base(getParam<std::string>("effective_base_name").empty() ? "" : getParam<std::string>("effective_base_name") + "_"),
    _damage_model(nullptr),
    _stress(declareProperty<RankTwoTensor>(_base_name + "stress")),
    _jacobian(declareProperty<RankFourTensor>(_base_name + "Jacobian_mult")),
    _timestep_limit(declareProperty<Real>(_base_name + "material_timestep_limit")),
    _effective_stress(getMaterialProperty<RankTwoTensor>(_effective_base + "stress")),
    _effective_jacobian(getMaterialProperty<RankFourTensor>(_effective_base + "Jacobian_mult")),
    _rotation_increment(getMaterialProperty<RankTwoTensor>(_effective_base + "rotation_increment"))
{
  if (_base_name == _effective_base)
    paramError("effective_base_name", "Must be different from base_name (empty selects unprefixed effective properties).");
  if (getParam<bool>("use_displaced_mesh"))
    paramError("use_displaced_mesh", "Damage stress requires the undisplaced mesh.");
}

void
RedbackDamageStress::initialSetup()
{
  if (isParamValid("damage_model") && !getParam<MaterialName>("damage_model").empty())
  {
    _damage_model = dynamic_cast<DamageBase *>(&getMaterialByName(getParam<MaterialName>("damage_model")));
    if (!_damage_model)
      paramError("damage_model", "Must name a non-AD MOOSE DamageBase material.");
  }
}

void
RedbackDamageStress::computeQpProperties()
{
  // The effective system owns its own history. Never feed damaged nominal stress
  // back into a plastic return map, or divide by 1-d at complete damage.
  _stress[_qp] = _effective_stress[_qp];
  _jacobian[_qp] = _effective_jacobian[_qp];
  _timestep_limit[_qp] = std::numeric_limits<Real>::max();
  if (_damage_model)
  {
    _damage_model->setQp(_qp);
    _damage_model->updateDamage();
    _damage_model->updateStressForDamage(_stress[_qp]);
    _damage_model->finiteStrainRotation(_rotation_increment[_qp]);
    _damage_model->updateJacobianMultForDamage(_jacobian[_qp]);
    _timestep_limit[_qp] = _damage_model->computeTimeStepLimit();
  }
}
