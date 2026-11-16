#include "InitializedFiniteStrain.h"
#include "libmesh/quadrature.h"
registerMooseObject("RedbackApp", InitializedFiniteStrain);

InputParameters
InitializedFiniteStrain::validParams()
{
  auto params = ComputeFiniteStrain::validParams();
  params.addClassDescription("Corotational finite strain with imported spatial history on an updated PFEM reference mesh.");
  params.addParam<std::vector<FunctionName>>("initial_total_strain", {},
      "Nine imported spatial strain components, row-major order.");
  params.addRangeCheckedParam<Real>("initial_state_tolerance", 1e-8,
      "initial_state_tolerance > 0", "Initial history and zero displacement-gradient tolerance.");
  return params;
}

InitializedFiniteStrain::InitializedFiniteStrain(const InputParameters & parameters)
  : ComputeFiniteStrain(parameters),
    _initial_total(*this, "initial_total_strain"),
    _state_tolerance(getParam<Real>("initial_state_tolerance"))
{
  if (!_eigenstrain_names.empty() || _volumetric_locking_correction || isParamValid("global_strain") || _use_hw)
    mooseError("InitializedFiniteStrain requires unmodified corotational kinematics without eigenstrains, global strain, locking correction, or HughesWinget decomposition.");
}

void
InitializedFiniteStrain::initQpStatefulProperties()
{
  ComputeIncrementalStrainBase::initQpStatefulProperties();
  _total_strain[_qp] = _initial_total.tensor(_t, _q_point[_qp], *_current_elem);
  if (!InitialMaterialTensor::finite(_total_strain[_qp]) ||
      (_total_strain[_qp]-_total_strain[_qp].transpose()).L2norm() >
          _state_tolerance*(1.0+_total_strain[_qp].L2norm()))
    mooseError("Initial finite-strain history must be finite and symmetric.");
  _mechanical_strain[_qp] = _total_strain[_qp];
  _strain_increment[_qp].zero();
  _strain_rate[_qp].zero();
}

void
InitializedFiniteStrain::computeProperties()
{
  for (_qp = 0; _qp < _qrule->n_points(); ++_qp)
  {
    if (_t_step <= 1)
    {
      const auto old_gradient = RankTwoTensor::initializeFromRows(
          (*_grad_disp_old[0])[_qp], (*_grad_disp_old[1])[_qp], (*_grad_disp_old[2])[_qp]);
      if (old_gradient.L2norm() > _state_tolerance)
        mooseError("InitializedFiniteStrain requires zero initial incremental displacement gradients on the updated mesh.");
    }
    auto F = RankTwoTensor::initializeFromRows(
        (*_grad_disp[0])[_qp], (*_grad_disp[1])[_qp], (*_grad_disp[2])[_qp]);
    F.addIa(1.0);
    if (!std::isfinite(F.det()) || F.det() <= 0.0)
      mooseException("InitializedFiniteStrain: nonpositive or nonfinite incremental Jacobian.");
  }
  ComputeFiniteStrain::computeProperties();
}
