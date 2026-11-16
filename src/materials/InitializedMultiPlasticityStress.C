#include "InitializedMultiPlasticityStress.h"
#include "SolidMechanicsPlasticJ2.h"
#include <algorithm>
#include <cmath>

registerMooseObject("RedbackApp", InitializedMultiPlasticityStress);

InputParameters
InitializedMultiPlasticityStress::validParams()
{
  InputParameters params = ComputeMultiPlasticityStress::validParams();
  params.addClassDescription(
      "Rate-independent MOOSE multi-plasticity with imported tensor and internal-variable history.");
  for (const auto & name : {"initial_stress", "initial_elastic_strain", "initial_plastic_strain"})
    params.addParam<std::vector<FunctionName>>(
        name, {}, "Nine initial tensor functions: xx xy xz yx yy yz zx zy zz. Defaults to zero.");
  params.addParam<FunctionName>(
      "initial_eqv_plastic_strain",
      "0",
      "Accumulated equivalent plastic strain; do not infer from final tensor.");
  params.addParam<std::vector<FunctionName>>(
      "initial_internal_parameters", {},
      "One initial internal-parameter function per plastic_models entry, in the same order. "
      "Defaults to zero. For a single J2 model, initial_eqv_plastic_strain is an alias.");
  // Tight enough to detect inconsistent state while allowing rounded exported data.
  params.addRangeCheckedParam<Real>("initial_state_tolerance",
                                    1e-8,
                                    "initial_state_tolerance > 0",
                                    "Absolute plus relative tolerance for imported state checks.");
  params.addParam<bool>("finite_strain", false, "Enable corotational finite-strain plasticity with InitializedFiniteStrain on an updated reference mesh.");
  params.set<bool>("perform_finite_strain_rotations") = false;
  return params;
}

InitializedMultiPlasticityStress::InitializedMultiPlasticityStress(
    const InputParameters & parameters)
  : ComputeMultiPlasticityStress(parameters),
    _initial_stress_tensor(*this, "initial_stress"),
    _initial_elastic_tensor(*this, "initial_elastic_strain"),
    _initial_plastic_tensor(*this, "initial_plastic_strain"),
    _initial_eqv(getFunction("initial_eqv_plastic_strain")),
    _single_j2(_num_models == 1 && dynamic_cast<const SolidMechanicsPlasticJ2 *>(_f[0])),
    _state_tolerance(getParam<Real>("initial_state_tolerance")),
    _mechanical_strain_old(getMaterialPropertyOld<RankTwoTensor>(_base_name + "mechanical_strain"))
{
  const auto & names = getParam<std::vector<FunctionName>>("initial_internal_parameters");
  if (!names.empty() && names.size() != _num_models)
    paramError("initial_internal_parameters", "Supply one function per plastic_models entry.");
  if (parameters.isParamSetByUser("initial_eqv_plastic_strain") &&
      (!_single_j2 || !names.empty()))
    paramError("initial_eqv_plastic_strain",
               "Use this alias only for a single J2 model without initial_internal_parameters.");
  for (const auto & name : names)
    _initial_internal.push_back(&getFunctionByName(name));
  if (_cosserat || _perform_finite_strain_rotations != getParam<bool>("finite_strain"))
    mooseError("InitializedMultiPlasticityStress requires matching finite_strain and perform_finite_strain_rotations settings, without Cosserat mechanics.");
}

void
InitializedMultiPlasticityStress::initQpStatefulProperties()
{
  ComputeMultiPlasticityStress::initQpStatefulProperties();
  _stress[_qp] = _initial_stress_tensor.tensor(_t, _q_point[_qp], *_current_elem);
  _elastic_strain[_qp] = _initial_elastic_tensor.tensor(_t, _q_point[_qp], *_current_elem);
  _plastic_strain[_qp] = _initial_plastic_tensor.tensor(_t, _q_point[_qp], *_current_elem);
  if (_initial_internal.empty() && _single_j2)
    _intnl[_qp][0] = InitialMaterialTensor::value(_initial_eqv, _t, _q_point[_qp], *_current_elem);
  for (unsigned int model = 0; model < _initial_internal.size(); ++model)
    _intnl[_qp][model] = InitialMaterialTensor::value(
        *_initial_internal[model], _t, _q_point[_qp], *_current_elem);
  for (const auto value : _intnl[_qp])
    if (!std::isfinite(value))
      paramError("initial_internal_parameters", "Internal parameters must be finite.");
  for (const auto * tensor : {&_stress[_qp], &_elastic_strain[_qp], &_plastic_strain[_qp]})
    if (!InitialMaterialTensor::finite(*tensor) ||
        (*tensor - tensor->transpose()).L2norm() > _state_tolerance * (1.0 + tensor->L2norm()))
      mooseError("Initial material tensors must be finite and symmetric.");
  if (_single_j2)
  {
    if (!std::isfinite(_intnl[_qp][0]) || _intnl[_qp][0] < 0.0)
      paramError("initial_eqv_plastic_strain", "Must be finite and nonnegative.");
    if (std::abs(_plastic_strain[_qp].trace()) >
        _state_tolerance * (1.0 + _plastic_strain[_qp].L2norm()))
      paramError("initial_plastic_strain", "J2 plastic strain must have zero trace.");
    const Real minimum_eqv = std::sqrt(2.0 / 3.0) * _plastic_strain[_qp].L2norm();
    if (_intnl[_qp][0] + _state_tolerance * (1.0 + minimum_eqv) < minimum_eqv)
      paramError("initial_eqv_plastic_strain",
                 "Accumulated strain is smaller than the equivalent plastic tensor norm.");
  }
  yieldFunction(_stress[_qp], _intnl[_qp], std::vector<bool>(_num_surfaces, true), _yf[_qp]);
  for (unsigned int model = 0; model < _num_models; ++model)
    for (const auto surface : _surfaces_given_model[model])
      if (!std::isfinite(_yf[_qp][surface]) || _yf[_qp][surface] > _f[model]->_f_tol)
        paramError("initial_stress",
                   _single_j2 ? "Imported stress is outside the J2 yield surface."
                              : "Imported stress is outside a plastic model yield surface.");
}

void
InitializedMultiPlasticityStress::computeQpStress()
{
  // Elasticity is not available in initQpStatefulProperties. Validate the old
  // imported state on the first step, before any return mapping can relax it.
  if (_t_step == 1)
  {
    const RankTwoTensor expected_stress = _elasticity_tensor[_qp] * _elastic_strain_old[_qp];
    if ((_stress_old[_qp] - expected_stress).L2norm() >
        _state_tolerance * (1.0 + std::max(_stress_old[_qp].L2norm(), expected_stress.L2norm())))
      mooseError(
          "Initial stress is inconsistent with elasticity_tensor * initial_elastic_strain.");
    const RankTwoTensor expected_strain = _elastic_strain_old[_qp] + _plastic_strain_old[_qp];
    if ((_mechanical_strain_old[_qp] - expected_strain).L2norm() >
        _state_tolerance * (1.0 + expected_strain.L2norm()))
      mooseError("Initial mechanical strain must equal initial elastic plus plastic strain.");
  }
  ComputeMultiPlasticityStress::computeQpStress();
}
