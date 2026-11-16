#include "InitializedIncrementalStrain.h"

registerMooseObject("RedbackApp", InitializedIncrementalStrain);

InputParameters
InitializedIncrementalStrain::validParams()
{
  InputParameters params = ComputeIncrementalStrain::validParams();
  params.addClassDescription(
      "Incremental small strain with initial history on the original reference mesh.");
  params.addParam<std::vector<FunctionName>>(
      "initial_total_strain",
      {},
      "Nine initial total strain functions: xx xy xz yx yy yz zx zy zz. Defaults to zero.");
  // Match the stress material's default tolerance for exported data.
  params.addRangeCheckedParam<Real>(
      "initial_state_tolerance",
      1e-8,
      "initial_state_tolerance > 0",
      "Absolute plus relative initial displacement/strain tolerance.");
  params.addParam<bool>("reset_reference", false,
      "Import accumulated small strain on an updated PFEM mesh with zero displacement ICs. "
      "Incremental small-strain mode; does not add finite-rotation objectivity.");
  return params;
}

InitializedIncrementalStrain::InitializedIncrementalStrain(const InputParameters & parameters)
  : ComputeIncrementalStrain(parameters),
    _initial_total(*this, "initial_total_strain"),
    _state_tolerance(getParam<Real>("initial_state_tolerance")),
    _reset_reference(getParam<bool>("reset_reference"))
{
  if (!_eigenstrain_names.empty())
    paramError("eigenstrain_names",
               "Imported small-strain history currently supports no eigenstrains.");
  if (_volumetric_locking_correction || isParamValid("global_strain"))
    mooseError(
        "InitializedIncrementalStrain currently requires unmodified displacement-derived strain.");
}

void
InitializedIncrementalStrain::initQpStatefulProperties()
{
  ComputeIncrementalStrain::initQpStatefulProperties();
  _total_strain[_qp] = _initial_total.tensor(_t, _q_point[_qp], *_current_elem);
  if (!InitialMaterialTensor::finite(_total_strain[_qp]) ||
      (_total_strain[_qp] - _total_strain[_qp].transpose()).L2norm() >
          _state_tolerance * (1.0 + _total_strain[_qp].L2norm()))
    paramError("initial_total_strain", "Initial total strain must be finite and symmetric.");
  _mechanical_strain[_qp] = _total_strain[_qp];
  _strain_increment[_qp].zero();
  _strain_rate[_qp].zero();
  // The deformation gradient must describe the restored displacement, not a reset mesh.
  _deformation_gradient[_qp] = RankTwoTensor::initializeFromRows(
      (*_grad_disp[0])[_qp], (*_grad_disp[1])[_qp], (*_grad_disp[2])[_qp]);
  _deformation_gradient[_qp].addIa(1.0);
}

void
InitializedIncrementalStrain::computeTotalStrainIncrement(RankTwoTensor & increment)
{
  if (_t_step == 1)
  {
    const auto gradient = RankTwoTensor::initializeFromRows(
        (*_grad_disp_old[0])[_qp], (*_grad_disp_old[1])[_qp], (*_grad_disp_old[2])[_qp]);
    const RankTwoTensor expected = 0.5 * (gradient + gradient.transpose());
    if (_reset_reference && gradient.L2norm() > _state_tolerance)
      mooseError("PFEM reset_reference requires zero initial displacement gradients.");
    if (!_reset_reference &&
        (_total_strain_old[_qp] - expected).L2norm() > _state_tolerance * (1.0 + expected.L2norm()))
      mooseError(
          "Initial total strain does not match restored displacement ICs on the original mesh.");
  }
  ComputeIncrementalStrain::computeTotalStrainIncrement(increment);
}
