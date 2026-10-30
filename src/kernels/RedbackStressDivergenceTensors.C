/****************************************************************/
/*               DO NOT MODIFY THIS HEADER                      */
/*     REDBACK - Rock mEchanics with Dissipative feedBACKs      */
/*                                                              */
/*              (c) 2014 CSIRO and UNSW Australia               */
/*                   ALL RIGHTS RESERVED                        */
/*                                                              */
/*            Prepared by CSIRO and UNSW Australia              */
/*                                                              */
/*            See COPYRIGHT for full restrictions               */
/****************************************************************/

#include "RedbackStressDivergenceTensors.h"

#include "ElasticityTensorTools.h"
#include "Material.h"
#include <cmath>

registerMooseObject("RedbackApp", RedbackStressDivergenceTensors);

InputParameters
RedbackStressDivergenceTensors::validParams()
{
  InputParameters params = Kernel::validParams();
  params.addParam<bool>("finite_strain_reference", false,
                       "Assemble first Piola stress on the reference mesh. Jacobian_mult must "
                       "contain the additive derivative of Cauchy stress with respect to F.");
  params.addRequiredParam<unsigned int>("component",
                                        "An integer corresponding to the direction the variable "
                                        "this kernel acts in. (0 for x, 1 for y, 2 for z)");
  params.addCoupledVar("disp_x", 0.0, "The x displacement");
  params.addCoupledVar("disp_y", 0.0, "The y displacement");
  params.addCoupledVar("disp_z", 0.0, "The z displacement");
  params.addCoupledVar("temp", 0.0, "The temperature");
  params.addCoupledVar("pore_pres", 0.0, "The pore fluid pressure");
  params.addParam<std::string>(
      "appended_property_name", "", "Name appended to material properties to make them unique");

  // Using the displaced mesh will be set in the solid mechanics action input
  // now.
  // params.set<bool>("use_displaced_mesh") = true;

  return params;
}

RedbackStressDivergenceTensors::RedbackStressDivergenceTensors(const InputParameters & parameters)
  : Kernel(parameters),
    _finite_strain_reference(getParam<bool>("finite_strain_reference")),
    _grad_disp_x(coupledGradient("disp_x")),
    _grad_disp_y(coupledGradient("disp_y")),
    _grad_disp_z(coupledGradient("disp_z")),
    _pore_pres(coupledValue("pore_pres")),

    _stress(getMaterialProperty<RankTwoTensor>("stress" +
                                               getParam<std::string>("appended_property_name"))),
    _Jacobian_mult(getMaterialProperty<RankFourTensor>(
        "Jacobian_mult" + getParam<std::string>("appended_property_name"))),
    // _d_stress_dT(getMaterialProperty<RankTwoTensor>("d_stress_dT"+
    // getParam<std::string>("appended_property_name"))),
    _component(getParam<unsigned int>("component")),
    _biot_coeff(getMaterialProperty<Real>("biot_coefficient")),

    _xdisp_coupled(isCoupled("disp_x")),
    _ydisp_coupled(isCoupled("disp_y")),
    _zdisp_coupled(isCoupled("disp_z")),
    _temp_coupled(isCoupled("temp")),
    _pore_pres_coupled(isCoupled("pore_pres")),

    _xdisp_var(_xdisp_coupled ? coupled("disp_x") : 0),
    _ydisp_var(_ydisp_coupled ? coupled("disp_y") : 0),
    _zdisp_var(_zdisp_coupled ? coupled("disp_z") : 0),
    _temp_var(_temp_coupled ? coupled("temp") : 0),
    _porepressure_var(_pore_pres_coupled ? coupled("pore_pres") : 0),

    _gravity_term(getMaterialProperty<RealVectorValue>("mixture_gravity_term"))
{
  if (_finite_strain_reference && getParam<bool>("use_displaced_mesh"))
    paramError("use_displaced_mesh", "First Piola assembly requires the reference mesh.");
}

RankTwoTensor
RedbackStressDivergenceTensors::deformationGradient() const
{
  RankTwoTensor F = RankTwoTensor::initializeFromRows(
      _grad_disp_x[_qp], _grad_disp_y[_qp], _grad_disp_z[_qp]);
  F.addIa(1.0);
  if (!std::isfinite(F.det()) || F.det() <= 0.0)
    mooseException("Reference stress-divergence: det(F) must remain positive.");
  return F;
}

RankTwoTensor
RedbackStressDivergenceTensors::totalCauchyStress() const
{
  RankTwoTensor sigma = _stress[_qp];
  if (_pore_pres_coupled)
    sigma.addIa(-_biot_coeff[_qp] * _pore_pres[_qp]);
  return sigma;
}

Real
RedbackStressDivergenceTensors::stressResidual()
{
  RankTwoTensor stress = totalCauchyStress();
  if (_finite_strain_reference)
  {
    const RankTwoTensor F = deformationGradient();
    stress = F.det() * stress * F.inverse().transpose();
  }
  return stress.row(_component) * _grad_test[_i][_qp];
}

Real
RedbackStressDivergenceTensors::displacementJacobian(unsigned int component)
{
  if (!_finite_strain_reference)
    return ElasticityTensorTools::elasticJacobian(
        _Jacobian_mult[_qp], _component, component, _grad_test[_i][_qp], _grad_phi[_j][_qp]);
  const RankTwoTensor F = deformationGradient();
  const RankTwoTensor inverse = F.inverse();
  const RankTwoTensor inverse_transpose = inverse.transpose();
  const RankTwoTensor sigma = totalCauchyStress();
  RankTwoTensor delta_F, delta_sigma;
  delta_F.zero();
  delta_sigma.zero();
  for (unsigned int L = 0; L < _mesh.dimension(); ++L)
  {
    delta_F(component, L) = _grad_phi[_j][_qp](L);
    for (unsigned int a = 0; a < 3; ++a)
      for (unsigned int b = 0; b < 3; ++b)
        delta_sigma(a, b) += _Jacobian_mult[_qp](a, b, component, L) * delta_F(component, L);
  }
  const RankTwoTensor delta_P = F.det() *
      ((inverse * delta_F).trace() * sigma * inverse_transpose +
       delta_sigma * inverse_transpose -
       sigma * inverse_transpose * delta_F.transpose() * inverse_transpose);
  return delta_P.row(_component) * _grad_test[_i][_qp];
}

Real
RedbackStressDivergenceTensors::computeQpResidual()
{
  if (_finite_strain_reference)
    return stressResidual() - _gravity_term[_qp](_component) * _test[_i][_qp];
  /* Handling the case where pore pressure is active. In this case pore pressure
   * is not depending on displacements (incompressible case) and the stresses of
   * TensorMechanics are now effective stresses
   * The quantity _poromech_stress is the total stress obeying to Terzaghi's
   * principle: poromech_stress(ij) = stress(ij) + biot_coefficient *
   * pore_pressure * delta(ij).
   * Jacobians are the same, since pore pressure is not depending on
   * displacements
   */

  if (_pore_pres_coupled)
  {
    _poromech_stress_row = _stress[_qp].row(_component);
    _poromech_stress_row(_component) -= _biot_coeff[_qp] * _pore_pres[_qp];
    // return (_poromech_stress_row - _gravity_term[_qp])* _grad_test[_i][_qp];
    return (_poromech_stress_row)*_grad_test[_i][_qp] -
           _gravity_term[_qp](_component) * _test[_i][_qp];

    // Note: 30th of October 2015: Negative signs in gravity and pore pressure
    // are being currently tested for the
    // correct sign convention.
    // In this configuration negative gravity_term because we consider positive
    // stresses in extension!
    // Thus, the gravity vector needs to be given with a negative component in Z
    // (e.g. 0 0 -9.81)
  }

  //  return (_stress[_qp].row(_component) - _gravity_term[_qp])*
  //  _grad_test[_i][_qp]; //TODO: Add the gravity kernel
  return (_stress[_qp].row(_component)) * _grad_test[_i][_qp] -
         _gravity_term[_qp](_component) * _test[_i][_qp]; // TODO: Add the gravity kernel
}

Real
RedbackStressDivergenceTensors::computeQpJacobian()
{
  if (_finite_strain_reference)
    return displacementJacobian(_component);
  return ElasticityTensorTools::elasticJacobian(
      _Jacobian_mult[_qp], _component, _component, _grad_test[_i][_qp], _grad_phi[_j][_qp]);
  /*Real result = ElasticityTensorTools::elasticJacobian(_Jacobian_mult[_qp], _component,
  _component, _grad_test[_i][_qp], _grad_phi[_j][_qp]); if (_var.number() != _porepressure_var)
    return result;
  return result + _phi[_j][_qp]*_grad_test[_i][_qp](_component);*/
}

Real
RedbackStressDivergenceTensors::computeQpOffDiagJacobian(unsigned int jvar)
{
  unsigned int coupled_component = 0;
  bool active(false);
  Real porepressure_term = 0;

  if (_xdisp_coupled && jvar == _xdisp_var)
  {
    coupled_component = 0;
    active = true;
  }
  else if (_ydisp_coupled && jvar == _ydisp_var)
  {
    coupled_component = 1;
    active = true;
  }
  else if (_zdisp_coupled && jvar == _zdisp_var)
  {
    coupled_component = 2;
    active = true;
  }

  // Porepressure term (disabled for now, doesn't seem to make any
  // difference...)
  // if (_pore_pres_coupled && jvar == _porepressure_var)
  //  porepressure_term = _phi[_j][_qp]*_grad_test[_i][_qp](_component);

  if (active)
    return displacementJacobian(coupled_component) + porepressure_term;

  if (_finite_strain_reference && _pore_pres_coupled && jvar == _porepressure_var)
  {
    const RankTwoTensor F = deformationGradient();
    return -F.det() * _biot_coeff[_qp] * _phi[_j][_qp] *
           (F.inverse().transpose().row(_component) * _grad_test[_i][_qp]);
  }

  if (_temp_coupled && jvar == _temp_var)
  {
    // return _d_stress_dT[_qp].rowDot(_component, _grad_test[_i][_qp]) *
    // _phi[_j][_qp];
    return 0.0 + porepressure_term; // (porepressure_term = 0 here)
  }

  return 0 + porepressure_term;
}
