/****************************************************************/
/*     REDBACK - Rock mEchanics with Dissipative feedBACKs      */
/*            See LICENSE for full restrictions                 */
/****************************************************************/

#include "ComputeHSElasticityTensor.h"

registerMooseObject("RedbackApp", ComputeHSElasticityTensor);

InputParameters
ComputeHSElasticityTensor::validParams()
{
  InputParameters params = ComputeElasticityTensorBase::validParams();
  params.addClassDescription(
      "Isotropic elasticity tensor of the Hardening Soil model: E_ur depends on the minor "
      "principal stress of the previous step, nu_ur is constant.");
  params.addRequiredRangeCheckedParam<Real>(
      "Eur_ref", "Eur_ref>0", "Unloading/reloading Young's modulus E_ur^ref at p_ref (stress)");
  params.addRequiredRangeCheckedParam<Real>(
      "nu_ur", "nu_ur>-1 & nu_ur<0.5", "Unloading/reloading Poisson's ratio nu_ur (constant)");
  params.addRequiredRangeCheckedParam<Real>(
      "p_ref", "p_ref>0", "Reference pressure p_ref (stress, positive)");
  params.addRequiredRangeCheckedParam<Real>(
      "m", "m>=0 & m<=1", "Power m of the stress dependency of the stiffness");
  params.addRangeCheckedParam<Real>(
      "cohesion", 0.0, "cohesion>=0", "Effective cohesion c used in the stiffness law (stress)");
  params.addRequiredRangeCheckedParam<Real>("friction_angle",
                                            "friction_angle>=0 & friction_angle<90",
                                            "Effective friction angle phi (degrees)");
  params.addRangeCheckedParam<Real>(
      "min_confining_stress",
      0.0,
      "min_confining_stress>=0",
      "Lower limit of the confining pressure used in the stiffness law (stress). Must be > 0 when "
      "cohesion = 0, since the old stress is zero in the first step");
  params.addParam<std::string>("stress_name",
                               "stress",
                               "Name of the effective stress property, "
                               "prefixed by base_name. Its OLD value is used");
  return params;
}

ComputeHSElasticityTensor::ComputeHSElasticityTensor(const InputParameters & parameters)
  : ComputeElasticityTensorBase(parameters),
    _eur_ref(getParam<Real>("Eur_ref")),
    _nu_ur(getParam<Real>("nu_ur")),
    _p_ref(getParam<Real>("p_ref")),
    _m(getParam<Real>("m")),
    _c_cos_phi(getParam<Real>("cohesion") *
               std::cos(getParam<Real>("friction_angle") * libMesh::pi / 180.0)),
    _sin_phi(std::sin(getParam<Real>("friction_angle") * libMesh::pi / 180.0)),
    _min_confining_stress(getParam<Real>("min_confining_stress")),
    _stress_old(
        getMaterialPropertyOld<RankTwoTensor>(_base_name + getParam<std::string>("stress_name"))),
    _youngs_modulus(declareProperty<Real>(_base_name + "hs_youngs_modulus"))
{
  if (_c_cos_phi + _p_ref * _sin_phi <= 0.0)
    paramError("friction_angle", "cohesion and friction_angle cannot both be zero");
  if (_m > 0.0 && _c_cos_phi + _min_confining_stress * _sin_phi <= 0.0)
    paramError("min_confining_stress",
               "must be positive when cohesion = 0, otherwise the stiffness vanishes at zero "
               "confining stress");

  // the tensor is isotropic but varies in time
  issueGuarantee(_elasticity_tensor_name, Guarantee::ISOTROPIC);
}

Real
ComputeHSElasticityTensor::stressLevelFactor() const
{
  std::vector<Real> eigvals;
  _stress_old[_qp].symmetricEigenvalues(eigvals); // ascending: eigvals[2] = sigma'_3
  const Real s = std::max(-eigvals[2], _min_confining_stress);
  return std::pow((_c_cos_phi + s * _sin_phi) / (_c_cos_phi + _p_ref * _sin_phi), _m);
}

void
ComputeHSElasticityTensor::fillElasticityTensor(Real E)
{
  _youngs_modulus[_qp] = E;
  _elasticity_tensor[_qp].fillSymmetricIsotropicEandNu(E, _nu_ur);
  // square root of the P-wave modulus, as ComputeIsotropicElasticityTensor
  _effective_stiffness[_qp] =
      std::sqrt(E * (1.0 - _nu_ur) / ((1.0 + _nu_ur) * (1.0 - 2.0 * _nu_ur)));
}

void
ComputeHSElasticityTensor::computeQpElasticityTensor()
{
  fillElasticityTensor(_eur_ref * stressLevelFactor());
}
