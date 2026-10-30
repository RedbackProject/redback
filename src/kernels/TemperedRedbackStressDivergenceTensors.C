#include "TemperedRedbackStressDivergenceTensors.h"

registerMooseObject("RedbackApp", TemperedRedbackStressDivergenceTensors);

InputParameters
TemperedRedbackStressDivergenceTensors::validParams()
{
  InputParameters params = RedbackStressDivergenceTensors::validParams();
  params.addClassDescription(
      "Stress-divergence kernel whose internal force and displacement Jacobian are multiplied "
      "by evolving scalar TFEM tempering.");
  params.set<bool>("finite_strain_reference") = true;
  params.set<bool>("use_displaced_mesh") = false;
  return params;
}

TemperedRedbackStressDivergenceTensors::TemperedRedbackStressDivergenceTensors(
    const InputParameters & parameters)
  : RedbackStressDivergenceTensors(parameters),
    _tfem_diffusion(getMaterialProperty<Real>("tfem_diffusion")),
    _jacobian_ratio(getMaterialProperty<Real>("jacobian_ratio")),
    _geometry_displacements(getMaterialProperty<RealVectorValue>("tfem_displacement_variables")),
    _contact_displacements(getMaterialProperty<RealVectorValue>("contact_displacement_variables"))
{
  if (!_finite_strain_reference)
    paramError("finite_strain_reference", "Tempered contact requires true.");
  if (getParam<bool>("use_displaced_mesh"))
    paramError("use_displaced_mesh", "Tempered contact requires false.");
  const char * names[] = {"disp_x", "disp_y", "disp_z"};
  for (unsigned int c = 0; c < _mesh.dimension(); ++c)
    if (!isCoupled(names[c]))
      paramError(names[c], "All spatial displacement components are required.");
  if (_component >= _mesh.dimension() || coupled(names[_component]) != _var.number())
    paramError("component", "Must match the kernel displacement variable and spatial dimension.");
}

Real
TemperedRedbackStressDivergenceTensors::computeQpResidual()
{
  // Reference-configuration evolving scalar tempering: integral eta * P(F) : Grad_X(v) dV_X.
  // Kernel supplies the unmodified reference JxW. Do not temper F or either
  // gradient: in a nonlinear law doing so would change the constitutive state.
  const char * names[] = {"disp_x", "disp_y", "disp_z"};
  for (unsigned int c = 0; c < _mesh.dimension(); ++c)
    if (_geometry_displacements[_qp](c) != coupled(names[c]) ||
        _contact_displacements[_qp](c) != coupled(names[c]))
      mooseError("Tempered contact kernel and materials must use identical displacement variables.");
  const Real stress_term = _tfem_diffusion[_qp] * stressResidual();
  const Real gravity_term =
      _gravity_term[_qp](_component) * _test[_i][_qp];
  return stress_term - gravity_term;
}

Real
TemperedRedbackStressDivergenceTensors::computeQpJacobian()
{
  return _tfem_diffusion[_qp] * displacementJacobian(_component) +
         temperingJacobian(_component);
}

Real
TemperedRedbackStressDivergenceTensors::computeQpOffDiagJacobian(unsigned int jvar)
{
  Real result = _tfem_diffusion[_qp] *
      RedbackStressDivergenceTensors::computeQpOffDiagJacobian(jvar);
  if (_xdisp_coupled && jvar == _xdisp_var)
    result += temperingJacobian(0);
  else if (_ydisp_coupled && jvar == _ydisp_var)
    result += temperingJacobian(1);
  else if (_zdisp_coupled && jvar == _zdisp_var)
    result += temperingJacobian(2);
  return result;
}

Real
TemperedRedbackStressDivergenceTensors::temperingJacobian(unsigned int component)
{
  // Equality uses the saturated (right) branch of min(1,r).
  if (_jacobian_ratio[_qp] >= 1.0)
    return 0.0;
  const RankTwoTensor inverse = deformationGradient().inverse();
  Real trace = 0.0;
  for (unsigned int L = 0; L < _mesh.dimension(); ++L)
    trace += inverse(L, component) * _grad_phi[_j][_qp](L);
  // Only internal force is differentiated here; gravity remains separate.
  return _tfem_diffusion[_qp] * trace * stressResidual();
}
