#pragma once

#include "ComputeFiniteStrainElasticStress.h"

/**
 * Standard MOOSE finite-strain elasticity with isotropic element-measure stiffening.
 *
 * The physical stress and tangent are multiplied by
 * max(1, J_reference / J_current). This is not a unilateral or directional
 * contact law; it is an intermediate isotropic closure model.
 */
class AreaStiffenedElasticMaterial : public ComputeFiniteStrainElasticStress
{
public:
  static InputParameters validParams();
  AreaStiffenedElasticMaterial(const InputParameters & parameters);

protected:
  virtual void computeQpStress() override;
  virtual void initQpStatefulProperties() override;

  const Real _maximum_stiffness_multiplier;
  const MaterialProperty<Real> & _reference_element_jacobian;
  const MaterialProperty<RankTwoTensor> & _deformation_gradient;
  MaterialProperty<Real> & _current_element_jacobian;
  MaterialProperty<Real> & _current_to_reference_area_ratio;
  MaterialProperty<Real> & _area_stiffness_multiplier;
};
