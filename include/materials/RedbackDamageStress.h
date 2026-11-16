#pragma once

#include "Material.h"
#include "DamageBase.h"

/** Optional MOOSE damage model applied to an independent effective-stress material system. */
class RedbackDamageStress : public Material
{
public:
  static InputParameters validParams();
  RedbackDamageStress(const InputParameters & parameters);
  void initialSetup() override;

protected:
  void computeQpProperties() override;
  const std::string _base_name;
  const std::string _effective_base;
  DamageBase * _damage_model;
  MaterialProperty<RankTwoTensor> & _stress;
  MaterialProperty<RankFourTensor> & _jacobian;
  MaterialProperty<Real> & _timestep_limit;
  const MaterialProperty<RankTwoTensor> & _effective_stress;
  const MaterialProperty<RankFourTensor> & _effective_jacobian;
  const MaterialProperty<RankTwoTensor> & _rotation_increment;
};
