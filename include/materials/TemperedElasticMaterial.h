#pragma once

#include "Material.h"
#include "RankFourTensor.h"
#include "RankTwoTensor.h"

/**
 * Legacy isotropic finite-strain elastic material.
 *
 * This object supplies an ordinary St. Venant--Kirchhoff Cauchy stress and
 * spatial numerical tangent. It contains no TFEM scaling and is retained for
 * compatibility; new elastic TFEM inputs can use standard MOOSE elasticity.
 */
class TemperedElasticMaterial : public Material
{
public:
  static InputParameters validParams();
  TemperedElasticMaterial(const InputParameters & parameters);

protected:
  virtual void computeQpProperties() override;
  virtual void initQpStatefulProperties() override;

  RankTwoTensor computeDeformationGradient() const;
  RankTwoTensor computeCauchyStress(const RankTwoTensor & F) const;
  RankFourTensor computeNumericalTangent(const RankTwoTensor & F) const;

  const VariableGradient & _grad_disp_x;
  const VariableGradient & _grad_disp_y;
  const VariableGradient & _grad_disp_z;

  const unsigned int _dim;
  const Real _youngs_modulus;
  const Real _poisson_ratio;
  const Real _lambda;
  const Real _mu;
  const Real _tangent_perturbation;

  MaterialProperty<RankTwoTensor> & _stress;
  MaterialProperty<RankFourTensor> & _Jacobian_mult;
  MaterialProperty<RankTwoTensor> & _strain;
  MaterialProperty<Real> & _biot_coefficient;
  MaterialProperty<RealVectorValue> & _mixture_gravity_term;

};
