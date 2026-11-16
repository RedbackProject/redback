#include "InitializedElasticStress.h"
#include <algorithm>

registerMooseObject("RedbackApp", InitializedElasticStress);

InputParameters
InitializedElasticStress::validParams()
{
  InputParameters params = ComputeFiniteStrainElasticStress::validParams();
  params.addClassDescription("MOOSE incremental elasticity with imported stress and strain history.");
  for (const auto & name : {"initial_stress", "initial_elastic_strain"})
    params.addParam<std::vector<FunctionName>>(
        name, {}, "Nine initial tensor functions: xx xy xz yx yy yz zx zy zz. Defaults to zero.");
  params.addRangeCheckedParam<Real>("initial_state_tolerance", 1e-8,
                                    "initial_state_tolerance > 0",
                                    "Absolute plus relative tolerance for imported state checks.");
  return params;
}

InitializedElasticStress::InitializedElasticStress(const InputParameters & parameters)
  : ComputeFiniteStrainElasticStress(parameters),
    _initial_stress_tensor(*this, "initial_stress"),
    _initial_elastic_tensor(*this, "initial_elastic_strain"),
    _state_tolerance(getParam<Real>("initial_state_tolerance")),
    _mechanical_strain_old(getMaterialPropertyOld<RankTwoTensor>(_base_name + "mechanical_strain"))
{
}

void
InitializedElasticStress::initQpStatefulProperties()
{
  ComputeFiniteStrainElasticStress::initQpStatefulProperties();
  _stress[_qp] = _initial_stress_tensor.tensor(_t, _q_point[_qp], *_current_elem);
  _elastic_strain[_qp] = _initial_elastic_tensor.tensor(_t, _q_point[_qp], *_current_elem);
  for (const auto * tensor : {&_stress[_qp], &_elastic_strain[_qp]})
    if (!InitialMaterialTensor::finite(*tensor) ||
        (*tensor - tensor->transpose()).L2norm() > _state_tolerance * (1 + tensor->L2norm()))
      mooseError("Initial elastic tensors must be finite and symmetric.");
}

void
InitializedElasticStress::computeQpStress()
{
  if (_t_step == 1)
  {
    const RankTwoTensor expected = _elasticity_tensor[_qp] * _elastic_strain_old[_qp];
    if ((_stress_old[_qp] - expected).L2norm() >
        _state_tolerance * (1 + std::max(_stress_old[_qp].L2norm(), expected.L2norm())))
      mooseError("Initial stress is inconsistent with elasticity_tensor * initial_elastic_strain.");
    if ((_mechanical_strain_old[_qp] - _elastic_strain_old[_qp]).L2norm() >
        _state_tolerance * (1 + _elastic_strain_old[_qp].L2norm()))
      mooseError("Initial mechanical strain must equal initial elastic strain.");
  }
  ComputeFiniteStrainElasticStress::computeQpStress();
}
