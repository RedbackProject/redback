#include "TemperedElasticMaterial.h"

registerMooseObject("RedbackApp", TemperedElasticMaterial);

InputParameters
TemperedElasticMaterial::validParams()
{
  InputParameters params = Material::validParams();
  params.addClassDescription(
      "Legacy finite-strain isotropic elastic material with no TFEM scaling.");
  params.addRequiredCoupledVar("disp_x", "The x displacement");
  params.addRequiredCoupledVar("disp_y", "The y displacement");
  params.addCoupledVar("disp_z", 0.0, "The z displacement");
  params.addRequiredRangeCheckedParam<Real>("youngs_modulus", "youngs_modulus > 0", "Young's modulus");
  params.addRangeCheckedParam<Real>(
      "poisson_ratio", 0.0, "poisson_ratio > -1 & poisson_ratio < 0.5", "Poisson's ratio");
  params.addRangeCheckedParam<Real>("tangent_perturbation",
                                    1e-8,
                                    "tangent_perturbation > 0",
                                    "Centered-difference strain perturbation for the spatial tangent");
  return params;
}

TemperedElasticMaterial::TemperedElasticMaterial(const InputParameters & parameters)
  : Material(parameters),
    _grad_disp_x(coupledGradient("disp_x")),
    _grad_disp_y(coupledGradient("disp_y")),
    _grad_disp_z(_mesh.dimension() == 3 ? coupledGradient("disp_z") : _grad_zero),
    _dim(_mesh.dimension()),
    _youngs_modulus(getParam<Real>("youngs_modulus")),
    _poisson_ratio(getParam<Real>("poisson_ratio")),
    _lambda(_youngs_modulus * _poisson_ratio /
            ((1.0 + _poisson_ratio) * (1.0 - 2.0 * _poisson_ratio))),
    _mu(_youngs_modulus / (2.0 * (1.0 + _poisson_ratio))),
    _tangent_perturbation(getParam<Real>("tangent_perturbation")),
    _stress(declareProperty<RankTwoTensor>("stress")),
    _Jacobian_mult(declareProperty<RankFourTensor>("Jacobian_mult")),
    _strain(declareProperty<RankTwoTensor>("strain")),
    _biot_coefficient(declareProperty<Real>("biot_coefficient")),
    _mixture_gravity_term(declareProperty<RealVectorValue>("mixture_gravity_term"))
{
  if (_dim != 2 && _dim != 3)
    mooseError("TemperedElasticMaterial is implemented only in 2D and 3D.");
}

RankTwoTensor
TemperedElasticMaterial::computeDeformationGradient() const
{
  RankTwoTensor F;
  F.zero();
  F.addIa(1.0);

  for (unsigned int j = 0; j < _dim; ++j)
  {
    F(0, j) += _grad_disp_x[_qp](j);
    F(1, j) += _grad_disp_y[_qp](j);
    if (_dim == 3)
      F(2, j) += _grad_disp_z[_qp](j);
  }
  return F;
}

void
TemperedElasticMaterial::initQpStatefulProperties()
{
  _stress[_qp].zero();
  _Jacobian_mult[_qp].zero();
  _strain[_qp].zero();
  _biot_coefficient[_qp] = 0.0;
  _mixture_gravity_term[_qp] = RealVectorValue(0.0, 0.0, 0.0);
}

RankTwoTensor
TemperedElasticMaterial::computeCauchyStress(const RankTwoTensor & F) const
{
  const Real J = F.det();
  if (J <= 0.0)
    mooseException("TemperedElasticMaterial: det(F) <= 0 in a nonlinear trial state.");

  RankTwoTensor I;
  I.zero();
  I.addIa(1.0);
  const RankTwoTensor E = 0.5 * (F.transpose() * F - I);
  const RankTwoTensor S = _lambda * E.trace() * I + 2.0 * _mu * E;
  return (F * S * F.transpose()) / J;
}

RankFourTensor
TemperedElasticMaterial::computeNumericalTangent(const RankTwoTensor & F) const
{
  RankFourTensor tangent;
  tangent.zero();

  RankTwoTensor I;
  I.zero();
  I.addIa(1.0);

  for (unsigned int k = 0; k < _dim; ++k)
    for (unsigned int l = 0; l < _dim; ++l)
    {
      RankTwoTensor d;
      d.zero();
      d(k, l) += 0.5 * _tangent_perturbation;
      d(l, k) += 0.5 * _tangent_perturbation;

      const RankTwoTensor sigma_plus = computeCauchyStress((I + d) * F);
      const RankTwoTensor sigma_minus = computeCauchyStress((I - d) * F);
      const RankTwoTensor derivative =
          (sigma_plus - sigma_minus) / (2.0 * _tangent_perturbation);

      for (unsigned int i = 0; i < _dim; ++i)
        for (unsigned int j = 0; j < _dim; ++j)
          tangent(i, j, k, l) = derivative(i, j);
    }

  return tangent;
}

void
TemperedElasticMaterial::computeQpProperties()
{
  const RankTwoTensor F = computeDeformationGradient();
  RankTwoTensor I;
  I.zero();
  I.addIa(1.0);

  _strain[_qp] = 0.5 * (F.transpose() * F - I);
  _stress[_qp] = computeCauchyStress(F);
  _Jacobian_mult[_qp] = computeNumericalTangent(F);
  _biot_coefficient[_qp] = 0.0;
  _mixture_gravity_term[_qp] = RealVectorValue(0.0, 0.0, 0.0);

}
