/****************************************************************/
/*     REDBACK - Rock mEchanics with Dissipative feedBACKs      */
/*            See LICENSE for full restrictions                 */
/****************************************************************/

#include "ComputeCamClayElasticityTensor.h"

registerMooseObject("RedbackApp", ComputeCamClayElasticityTensor);

InputParameters
ComputeCamClayElasticityTensor::validParams()
{
  InputParameters params = ComputeElasticityTensorBase::validParams();
  params.addClassDescription(
      "Isotropic elasticity tensor of the Cam Clay models: the bulk modulus is proportional to "
      "the mean pressure of the previous step, the Poisson's ratio is constant.");
  params.addRequiredRangeCheckedParam<Real>(
      "kappa_star",
      "kappa_star>0",
      "Modified swelling index kappa* = kappa / v0: slope of the unloading-reloading line in the "
      "plane of the volumetric strain and ln(p')");
  params.addRequiredRangeCheckedParam<Real>(
      "poissons_ratio", "poissons_ratio>-1 & poissons_ratio<0.5", "Poisson's ratio (constant)");
  params.addRequiredRangeCheckedParam<Real>(
      "min_pressure",
      "min_pressure>0",
      "Lower limit of the mean pressure used in the bulk modulus (stress, positive). The old "
      "stress is zero in the first step unless the stress material has an initial stress");
  params.addParam<std::string>("stress_name",
                               "stress",
                               "Name of the effective stress property, "
                               "prefixed by base_name. Its OLD value is used");
  return params;
}

ComputeCamClayElasticityTensor::ComputeCamClayElasticityTensor(const InputParameters & parameters)
  : ComputeElasticityTensorBase(parameters),
    _kappa_star(getParam<Real>("kappa_star")),
    _nu(getParam<Real>("poissons_ratio")),
    _min_pressure(getParam<Real>("min_pressure")),
    _stress_old(
        getMaterialPropertyOld<RankTwoTensor>(_base_name + getParam<std::string>("stress_name"))),
    _bulk_modulus(declareProperty<Real>(_base_name + "cam_clay_bulk_modulus"))
{
  // the tensor is isotropic but varies in time
  issueGuarantee(_elasticity_tensor_name, Guarantee::ISOTROPIC);
}

void
ComputeCamClayElasticityTensor::computeQpElasticityTensor()
{
  const Real K = std::max(-_stress_old[_qp].trace() / 3.0, _min_pressure) / _kappa_star;
  const Real E = 3.0 * K * (1.0 - 2.0 * _nu);
  _bulk_modulus[_qp] = K;
  _elasticity_tensor[_qp].fillSymmetricIsotropicEandNu(E, _nu);
  // square root of the P-wave modulus, as ComputeIsotropicElasticityTensor
  _effective_stiffness[_qp] = std::sqrt(E * (1.0 - _nu) / ((1.0 + _nu) * (1.0 - 2.0 * _nu)));
}
