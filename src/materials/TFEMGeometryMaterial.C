#include "TFEMGeometryMaterial.h"

#include "libmesh/elem.h"
#include "RankTwoTensor.h"

#include <algorithm>
#include <cmath>

registerMooseObject("RedbackApp", TFEMGeometryMaterial);

InputParameters
TFEMGeometryMaterial::validParams()
{
  InputParameters params = Material::validParams();
  params.addClassDescription(
      "Computes evolving current-measure scalar TFEM tempering for TRI3 and TET4 elements.");
  params.addRequiredCoupledVar("disp_x", "Reference x displacement");
  params.addRequiredCoupledVar("disp_y", "Reference y displacement");
  params.addCoupledVar("disp_z", 0.0, "Reference z displacement (required in 3D)");
  params.addParam<Real>(
      "J_min",
      0.0,
      "Positive threshold: twice area in 2D or six times volume in 3D.");
  params.addParam<Real>("minimum_jacobian",
                        0.0,
                        "Deprecated constant-J_min compatibility alias. Use J_min instead.");
  return params;
}

TFEMGeometryMaterial::TFEMGeometryMaterial(const InputParameters & parameters)
  : Material(parameters),
    _J_min(getParam<Real>("J_min") > 0.0 ? getParam<Real>("J_min")
                                         : getParam<Real>("minimum_jacobian")),
    _grad_disp_x(coupledGradient("disp_x")),
    _grad_disp_y(coupledGradient("disp_y")),
    _grad_disp_z(coupledGradient("disp_z")),
    _displacement_variables(declareProperty<RealVectorValue>("tfem_displacement_variables")),
    _current_tfem_jacobian(declareProperty<Real>("current_tfem_jacobian")),
    _reference_element_jacobian(declareProperty<Real>("reference_element_jacobian")),
    _minimum_element_jacobian(declareProperty<Real>("minimum_element_jacobian")),
    _jacobian_ratio(declareProperty<Real>("jacobian_ratio")),
    _tfem_diffusion(declareProperty<Real>("tfem_diffusion")),
    _tempering_factor(declareProperty<Real>("tempering_factor"))
{
  if (!std::isfinite(getParam<Real>("J_min")) || getParam<Real>("J_min") < 0.0)
    paramError("J_min", "must be finite and nonnegative (zero selects the deprecated alias).");
  if (!std::isfinite(getParam<Real>("minimum_jacobian")) ||
      getParam<Real>("minimum_jacobian") < 0.0)
    paramError("minimum_jacobian", "must be finite and nonnegative.");
  if (_mesh.dimension() == 3 && !isCoupled("disp_z"))
    paramError("disp_z", "is required in 3D.");
  if (getParam<bool>("use_displaced_mesh"))
    paramError("use_displaced_mesh", "TFEM requires the fixed reference element geometry.");
  if (getParam<Real>("J_min") > 0.0 && getParam<Real>("minimum_jacobian") > 0.0)
    paramError("J_min", "Do not specify both J_min and its deprecated minimum_jacobian alias.");
  if (!std::isfinite(_J_min) || _J_min <= 0.0)
    paramError("J_min", "must be supplied as a finite positive constant.");
}

Real
TFEMGeometryMaterial::computeReferenceJacobian() const
{
  if (_mesh.dimension() != 2 && _mesh.dimension() != 3)
    mooseError("TFEMGeometryMaterial supports only spatial dimensions 2 and 3.");
  if ((_mesh.dimension() == 2 && _current_elem->type() != libMesh::TRI3) ||
      (_mesh.dimension() == 3 && _current_elem->type() != libMesh::TET4))
    mooseError("TFEMGeometryMaterial requires TRI3 or TET4.");
  // Signed reference mapping: volume() alone may hide reversed connectivity.
  const Point a = _current_elem->point(1) - _current_elem->point(0);
  const Point b = _current_elem->point(2) - _current_elem->point(0);
  const Real signed_J = _mesh.dimension() == 2
      ? a(0) * b(1) - a(1) * b(0)
      : a * b.cross(_current_elem->point(3) - _current_elem->point(0));
  if (!std::isfinite(signed_J) || signed_J <= 0.0)
    mooseError("TFEMGeometryMaterial: invalid reference orientation, element ", _current_elem->id());

  const Real measure = _current_elem->volume();
  if (!std::isfinite(measure) || measure <= 0.0)
    mooseError("TFEMGeometryMaterial requires a positive reference element measure.");

  if (_mesh.dimension() == 2)
    return 2.0 * measure;
  if (_mesh.dimension() == 3)
    return 6.0 * measure;

  mooseError("TFEMGeometryMaterial is implemented only in 2D and 3D.");
  return 0.0;
}

void
TFEMGeometryMaterial::computeQpProperties()
{
  RankTwoTensor F = RankTwoTensor::initializeFromRows(
      _grad_disp_x[_qp], _grad_disp_y[_qp], _grad_disp_z[_qp]);
  F.addIa(1.0);
  const Real det_F = F.det();
  if (!std::isfinite(det_F) || det_F <= 0.0)
    mooseException("TFEMGeometryMaterial: invalid det(F) in nonlinear trial state.");
  _displacement_variables[_qp] = RealVectorValue(
      coupled("disp_x"), coupled("disp_y"), isCoupled("disp_z") ? coupled("disp_z") : -1.0);
  const Real J_elem_ref = computeReferenceJacobian();
  const Real ratio = J_elem_ref * det_F / _J_min;
  if (!std::isfinite(ratio) || ratio <= 0.0)
    mooseException("TFEMGeometryMaterial: invalid current Jacobian ratio in trial state.");
  _current_tfem_jacobian[_qp] = J_elem_ref * det_F;

  _reference_element_jacobian[_qp] = J_elem_ref;
  _minimum_element_jacobian[_qp] = _J_min;
  _jacobian_ratio[_qp] = ratio;
  _tfem_diffusion[_qp] = std::min(1.0, ratio);
  _tempering_factor[_qp] = _tfem_diffusion[_qp];
}
