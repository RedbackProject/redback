#include "AreaStiffenedElasticMaterial.h"

#include <algorithm>

registerMooseObject("RedbackApp", AreaStiffenedElasticMaterial);

InputParameters
AreaStiffenedElasticMaterial::validParams()
{
  InputParameters params = ComputeFiniteStrainElasticStress::validParams();
  params.addClassDescription(
      "Standard finite-strain elastic stress isotropically stiffened by the ratio of reference "
      "to current element measure.");
  params.addRangeCheckedParam<Real>(
      "maximum_stiffness_multiplier",
      1e6,
      "maximum_stiffness_multiplier >= 1",
      "Upper bound on reference/current measure stiffening for numerical safety");
  return params;
}

AreaStiffenedElasticMaterial::AreaStiffenedElasticMaterial(
    const InputParameters & parameters)
  : ComputeFiniteStrainElasticStress(parameters),
    _maximum_stiffness_multiplier(getParam<Real>("maximum_stiffness_multiplier")),
    _reference_element_jacobian(getMaterialProperty<Real>("reference_element_jacobian")),
    _deformation_gradient(getMaterialProperty<RankTwoTensor>(_base_name + "deformation_gradient")),
    _current_element_jacobian(declareProperty<Real>("current_element_jacobian")),
    _current_to_reference_area_ratio(
        declareProperty<Real>("current_to_reference_area_ratio")),
    _area_stiffness_multiplier(declareProperty<Real>("area_stiffness_multiplier"))
{
}

void
AreaStiffenedElasticMaterial::initQpStatefulProperties()
{
  ComputeFiniteStrainElasticStress::initQpStatefulProperties();
  _current_element_jacobian[_qp] = _reference_element_jacobian[_qp];
  _current_to_reference_area_ratio[_qp] = 1.0;
  _area_stiffness_multiplier[_qp] = 1.0;
}

void
AreaStiffenedElasticMaterial::computeQpStress()
{
  ComputeFiniteStrainElasticStress::computeQpStress();

  const Real current_to_reference_ratio = _deformation_gradient[_qp].det();
  if (current_to_reference_ratio <= 0.0)
    mooseException("AreaStiffenedElasticMaterial: current element measure is non-positive.");

  const Real multiplier =
      std::min(_maximum_stiffness_multiplier,
               std::max(1.0, 1.0 / current_to_reference_ratio));

  _current_element_jacobian[_qp] =
      _reference_element_jacobian[_qp] * current_to_reference_ratio;
  _current_to_reference_area_ratio[_qp] = current_to_reference_ratio;
  _area_stiffness_multiplier[_qp] = multiplier;
  _stress[_qp] *= multiplier;
  _Jacobian_mult[_qp] *= multiplier;

  // For m=1/J, dm/d(epsilon_kl)=-m delta_kl under a spatial strain
  // perturbation. Include this contribution so the kernel sees the tangent of
  // the complete area-stiffened stress, not merely a scaled elastic tangent.
  if (current_to_reference_ratio < 1.0 && multiplier < _maximum_stiffness_multiplier)
    for (unsigned int i = 0; i < LIBMESH_DIM; ++i)
      for (unsigned int j = 0; j < LIBMESH_DIM; ++j)
        for (unsigned int k = 0; k < LIBMESH_DIM; ++k)
          _Jacobian_mult[_qp](i, j, k, k) -= _stress[_qp](i, j);
}
