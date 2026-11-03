/****************************************************************/
/*     REDBACK - Rock mEchanics with Dissipative feedBACKs      */
/*            See LICENSE for full restrictions                 */
/****************************************************************/

#include "SolidMechanicsPlasticHSShear.h"
#include "HSSmoothing.h"
#include "RankFourTensor.h"
#include "libmesh/utility.h"

registerMooseObject("RedbackApp", SolidMechanicsPlasticHSShear);

InputParameters
SolidMechanicsPlasticHSShear::validParams()
{
  InputParameters params = SolidMechanicsPlasticModel::validParams();
  params.addClassDescription(
      "Shear hardening surface of the Hardening Soil model, with Mohr-Coulomb failure and "
      "Rowe's dilatancy, for ComputeMultiPlasticityStress.");
  params.addRequiredRangeCheckedParam<Real>(
      "E50_ref",
      "E50_ref>0",
      "Secant Young's modulus at 50 % of q_f in a drained triaxial test at -sigma'_3 = p_ref "
      "(stress)");
  params.addRequiredRangeCheckedParam<Real>(
      "Eur_ref",
      "Eur_ref>0",
      "Unloading/reloading Young's modulus at p_ref (stress), as in the elasticity tensor");
  params.addRequiredRangeCheckedParam<Real>("p_ref", "p_ref>0", "Reference pressure (stress)");
  params.addRequiredRangeCheckedParam<Real>(
      "m", "m>=0 & m<=1", "Power m of the stress dependency of E50 and E_ur");
  params.addRangeCheckedParam<Real>(
      "cohesion", 0.0, "cohesion>=0", "Effective cohesion c (stress)");
  params.addRequiredRangeCheckedParam<Real>("friction_angle",
                                            "friction_angle>=0 & friction_angle<90",
                                            "Effective (peak) friction angle phi (degrees)");
  params.addRangeCheckedParam<Real>(
      "dilation_angle",
      0.0,
      "dilation_angle>-90 & dilation_angle<90",
      "Dilation angle psi at failure (degrees); defines the critical-state friction angle");
  params.addParam<MooseEnum>(
      "dilatancy",
      MooseEnum("hs hssmall", "hs"),
      "Mobilised dilatancy: hs (Rowe with the Hardening Soil cut-offs) or hssmall (Li & Dafalias "
      "contraction below the critical-state friction angle, needs dilation_angle >= 0)");
  params.addRangeCheckedParam<Real>(
      "failure_ratio", 0.9, "failure_ratio>0 & failure_ratio<1", "Failure ratio R_f = q_f / q_a");
  params.addRangeCheckedParam<Real>(
      "min_confining_stress",
      0.0,
      "min_confining_stress>=0",
      "Lower limit of the confining pressure used in E50, E_ur and q_a (stress). Must be > 0 "
      "when cohesion = 0");
  params.addRangeCheckedParam<Real>(
      "edge_smoothing",
      "edge_smoothing>0",
      "Smoothing length of the extreme principal stresses (stress). Default 1e-3 p_ref");
  return params;
}

SolidMechanicsPlasticHSShear::SolidMechanicsPlasticHSShear(const InputParameters & parameters)
  : SolidMechanicsPlasticModel(parameters),
    _e50_ref(getParam<Real>("E50_ref")),
    _eur_ref(getParam<Real>("Eur_ref")),
    _p_ref(getParam<Real>("p_ref")),
    _m(getParam<Real>("m")),
    _c_cos_phi(getParam<Real>("cohesion") *
               std::cos(getParam<Real>("friction_angle") * libMesh::pi / 180.0)),
    _sin_phi(std::sin(getParam<Real>("friction_angle") * libMesh::pi / 180.0)),
    _sin_psi(std::sin(getParam<Real>("dilation_angle") * libMesh::pi / 180.0)),
    _psi_positive(getParam<Real>("dilation_angle") > 0.0),
    _sin_phi_cv((_sin_phi - _sin_psi) / (1.0 - _sin_phi * _sin_psi)),
    _rf(getParam<Real>("failure_ratio")),
    _min_confining_stress(getParam<Real>("min_confining_stress")),
    _x_star(0.5 * (1.0 + _rf)),
    _delta(isParamValid("edge_smoothing") ? getParam<Real>("edge_smoothing") : 1e-3 * _p_ref),
    _k_fail(_rf * ((2.0 - _rf) / (1.0 - _rf) - 2.0 * _e50_ref / _eur_ref)),
    _small_strain_dilatancy(getParam<MooseEnum>("dilatancy") == "hssmall"),
    _sin_phi_m_min(_sin_phi / (2.0 - _sin_phi)),
    _shifted_ref(_c_cos_phi + _p_ref * _sin_phi),
    _qa_per_shifted(2.0 / ((1.0 - _sin_phi) * _rf))
{
  if (_c_cos_phi + _p_ref * _sin_phi <= 0.0)
    paramError("friction_angle", "cohesion and friction_angle cannot both be zero");
  if (_c_cos_phi + _min_confining_stress * _sin_phi <= 0.0)
    paramError("min_confining_stress",
               "must be positive when cohesion = 0, otherwise q_a and E50 vanish at zero "
               "confining stress");
  if (getParam<Real>("dilation_angle") > getParam<Real>("friction_angle"))
    paramError("dilation_angle", "must not exceed friction_angle");
  if (_small_strain_dilatancy && getParam<Real>("dilation_angle") < 0.0)
    paramError("dilatancy", "hssmall needs dilation_angle >= 0");
  if (_eur_ref * (2.0 - _rf) <= 2.0 * _e50_ref)
    paramError("Eur_ref",
               "must satisfy Eur_ref (2 - failure_ratio) > 2 E50_ref, otherwise the hardening "
               "function fbar decreases with q at small q (negative plastic strain)");
}

std::string
SolidMechanicsPlasticHSShear::modelName() const
{
  return "HSShear";
}

Real
SolidMechanicsPlasticHSShear::confiningPressure(Real s3) const
{
  // sigma_3 = max(-S3, min_confining_stress), compression positive
  return std::max(-s3, _min_confining_stress);
}

Real
SolidMechanicsPlasticHSShear::dConfiningPressure_ds3(Real s3) const
{
  // chain rule d(-S3)/dS3 = -1 above the floor, 0 on it
  return -s3 > _min_confining_stress ? -1.0 : 0.0;
}

Real
SolidMechanicsPlasticHSShear::stiffnessE50(Real s3) const
{
  // E50 = E50_ref ((c cos(phi) + sigma_3 sin(phi)) / (c cos(phi) + p_ref sin(phi)))^m
  const Real shifted = _c_cos_phi + confiningPressure(s3) * _sin_phi;
  return _e50_ref * std::pow(shifted / _shifted_ref, _m);
}

Real
SolidMechanicsPlasticHSShear::dStiffnessE50_ds3(Real s3) const
{
  // dE50/dS3 = m E50 / (c cos(phi) + sigma_3 sin(phi)) * sin(phi) dsigma_3/dS3
  const Real shifted = _c_cos_phi + confiningPressure(s3) * _sin_phi;
  return _m * stiffnessE50(s3) / shifted * _sin_phi * dConfiningPressure_ds3(s3);
}

Real
SolidMechanicsPlasticHSShear::strengthQa(Real s3) const
{
  // q_a = q_f / R_f,  q_f = 2 (c cos(phi) + sigma_3 sin(phi)) / (1 - sin(phi))
  return _qa_per_shifted * (_c_cos_phi + confiningPressure(s3) * _sin_phi);
}

Real
SolidMechanicsPlasticHSShear::dStrengthQa_ds3(Real s3) const
{
  return _qa_per_shifted * _sin_phi * dConfiningPressure_ds3(s3);
}

Real
SolidMechanicsPlasticHSShear::hyperbola(Real x) const
{
  if (x <= _x_star)
    return x / (1.0 - x);
  return _x_star / (1.0 - _x_star) + dHyperbola(x) * (x - _x_star);
}

Real
SolidMechanicsPlasticHSShear::dHyperbola(Real x) const
{
  return 1.0 / Utility::pow<2>(1.0 - std::min(x, _x_star));
}

Real
SolidMechanicsPlasticHSShear::sinPhiM(Real smin, Real smax) const
{
  // sin(phi_m) = num / den (Eqn 6-16 multiplied by -sin(phi)), capped at sin(phi)
  const Real num = (smax - smin) * _sin_phi;
  const Real den = 2.0 * _c_cos_phi - (smin + smax) * _sin_phi;
  if (num >= _sin_phi * den) // also covers den <= 0
    return _sin_phi;
  return num / den;
}

Real
SolidMechanicsPlasticHSShear::dSinPhiM_dsmin(Real smin, Real smax) const
{
  const Real num = (smax - smin) * _sin_phi;
  const Real den = 2.0 * _c_cos_phi - (smin + smax) * _sin_phi;
  if (num >= _sin_phi * den)
    return 0.0;
  return _sin_phi * (num - den) / Utility::pow<2>(den);
}

Real
SolidMechanicsPlasticHSShear::dSinPhiM_dsmax(Real smin, Real smax) const
{
  const Real num = (smax - smin) * _sin_phi;
  const Real den = 2.0 * _c_cos_phi - (smin + smax) * _sin_phi;
  if (num >= _sin_phi * den)
    return 0.0;
  return _sin_phi * (num + den) / Utility::pow<2>(den);
}

Real
SolidMechanicsPlasticHSShear::sinPsiM(Real x) const
{
  if (_sin_phi == 0.0)
    return 0.0;
  // Rowe's value (Eqn 6-15)
  const Real rowe = (x - _sin_phi_cv) / (1.0 - x * _sin_phi_cv);
  if (_small_strain_dilatancy && rowe < 0.0)
    return sinPsiContractive(x);
  // Eqn 6-15 (PLAXIS Material Models Manual, ch. 6.4): psi_m = 0 for sin(phi_m) < 3/4 sin(phi)
  if (x < 0.75 * _sin_phi)
    return 0.0;
  if (!_psi_positive)
    return _sin_psi;
  return std::max(rowe, 0.0);
}

Real
SolidMechanicsPlasticHSShear::dSinPsiM(Real x) const
{
  if (_sin_phi == 0.0)
    return 0.0;
  const Real a = _sin_phi_cv;
  const Real rowe = (x - a) / (1.0 - x * a);
  if (_small_strain_dilatancy && rowe < 0.0)
    return dSinPsiContractive(x);
  if (x < 0.75 * _sin_phi || !_psi_positive || rowe <= 0.0)
    return 0.0;
  return (1.0 - a * a) / Utility::pow<2>(1.0 - x * a);
}

Real
SolidMechanicsPlasticHSShear::sinPsiContractive(Real x) const
{
  // Eqn 7-19 to 7-23: sin(psi_m) = (-M_c (M_c/M_d q/q_a)^(1/15) + M_d) / 10,
  // M_c = 6 sin(phi_cv) / (3 - sin(phi_cv)), M_d = 6 x / (3 - x),
  // q/q_a = max((1 - sin(phi_cv)) / sin(phi_cv) x / (1 - x), 1e-4), x = max(sin(phi_m), 7-23)
  const Real a = _sin_phi_cv;
  x = std::max(x, _sin_phi_m_min);
  const Real mc = 6.0 * a / (3.0 - a);
  const Real md = 6.0 * x / (3.0 - x);
  const Real r = std::max((1.0 - a) / a * x / (1.0 - x), 1e-4);
  return (-mc * std::pow(mc / md * r, 1.0 / 15.0) + md) / 10.0;
}

Real
SolidMechanicsPlasticHSShear::dSinPsiContractive(Real x) const
{
  // derivative of sinPsiContractive with respect to sin(phi_m); 0 below the floor of Eqn 7-23
  if (x < _sin_phi_m_min)
    return 0.0;
  const Real a = _sin_phi_cv;
  const Real mc = 6.0 * a / (3.0 - a);
  const Real md = 6.0 * x / (3.0 - x);
  const Real dmd = 18.0 / Utility::pow<2>(3.0 - x);
  Real r = (1.0 - a) / a * x / (1.0 - x);
  Real dr = (1.0 - a) / a / Utility::pow<2>(1.0 - x);
  if (r < 1e-4)
  {
    r = 1e-4;
    dr = 0.0;
  }
  const Real y = mc / md * r;
  const Real dy = mc * (dr * md - r * dmd) / (md * md);
  return (-mc * std::pow(y, 1.0 / 15.0) / (15.0 * y) * dy + dmd) / 10.0;
}

SolidMechanicsPlasticHSShear::ShearState
SolidMechanicsPlasticHSShear::shearState(const RankTwoTensor & stress) const
{
  ShearState s;
  stress.symmetricEigenvaluesEigenvectors(s.eig, s.vec);
  s.smax = HSSmoothing::smoothMax(s.eig, _delta);
  s.smin = HSSmoothing::smoothMin(s.eig, _delta);
  s.dsmax = HSSmoothing::dSmoothMax(s.eig, s.vec, _delta);
  s.dsmin = HSSmoothing::dSmoothMin(s.eig, s.vec, _delta);
  return s;
}

Real
SolidMechanicsPlasticHSShear::yieldFunction(const RankTwoTensor & stress, Real intnl) const
{
  const ShearState s = shearState(stress);
  const Real e50 = stiffnessE50(s.smax);
  const Real qa = strengthQa(s.smax);
  const Real q = s.smax - s.smin;
  // E50 gamma_p, capped at its failure value K q_a (Mohr-Coulomb)
  const Real capped_hardening = std::min(e50 * intnl, _k_fail * qa);
  return (2.0 - _rf) * qa * hyperbola(q / qa) - 2.0 * _e50_ref / _eur_ref * q - capped_hardening;
}

RankTwoTensor
SolidMechanicsPlasticHSShear::dyieldFunction_dstress(const RankTwoTensor & stress, Real intnl) const
{
  const ShearState s = shearState(stress);
  const Real e50 = stiffnessE50(s.smax);
  const Real de50_ds3 = dStiffnessE50_ds3(s.smax);
  const Real qa = strengthQa(s.smax);
  const Real dqa_ds3 = dStrengthQa_ds3(s.smax);
  const Real x = (s.smax - s.smin) / qa;
  const Real phi = hyperbola(x);
  const Real dphi = dHyperbola(x);
  // F = (2 - R_f) q_a(S3) phi((S3 - S1) / q_a) - 2 E50_ref / E_ur_ref (S3 - S1)
  //     - min(E50(S3) gamma_p, K q_a(S3))
  const Real df_dq = (2.0 - _rf) * dphi - 2.0 * _e50_ref / _eur_ref;
  // the min selects E50 gamma_p during hardening, K q_a on the failure plateau
  const bool hardening = e50 * intnl < _k_fail * qa;
  const Real dcapped_ds3 = hardening ? intnl * de50_ds3 : _k_fail * dqa_ds3;
  const Real df_dsmax = df_dq + (2.0 - _rf) * (phi - x * dphi) * dqa_ds3 - dcapped_ds3;
  const Real df_dsmin = -df_dq;
  return df_dsmax * s.dsmax + df_dsmin * s.dsmin;
}

Real
SolidMechanicsPlasticHSShear::dyieldFunction_dintnl(const RankTwoTensor & stress, Real intnl) const
{
  const ShearState s = shearState(stress);
  const Real e50 = stiffnessE50(s.smax);
  const Real qa = strengthQa(s.smax);
  // -E50 during hardening, 0 on the failure plateau (perfect plasticity)
  const bool hardening = e50 * intnl < _k_fail * qa;
  return hardening ? -e50 : 0.0;
}

RankTwoTensor
SolidMechanicsPlasticHSShear::flowPotential(const RankTwoTensor & stress, Real /*intnl*/) const
{
  const ShearState s = shearState(stress);
  const Real sin_psi_m = sinPsiM(sinPhiM(s.smin, s.smax));
  // r = dg/dsigma at fixed psi_m, g = (S3 - S1)/2 + (S3 + S1)/2 sin(psi_m)
  const Real dg_dsmax = 0.5 * (1.0 + sin_psi_m);
  const Real dg_dsmin = 0.5 * (sin_psi_m - 1.0);
  return dg_dsmax * s.dsmax + dg_dsmin * s.dsmin;
}

RankFourTensor
SolidMechanicsPlasticHSShear::dflowPotential_dstress(const RankTwoTensor & stress,
                                                     Real /*intnl*/) const
{
  const ShearState s = shearState(stress);
  const Real sin_phi_m = sinPhiM(s.smin, s.smax);
  const Real sin_psi_m = sinPsiM(sin_phi_m);
  const Real dg_dsmax = 0.5 * (1.0 + sin_psi_m);
  const Real dg_dsmin = 0.5 * (sin_psi_m - 1.0);

  // r = dg/dS3 dS3/dsigma + dg/dS1 dS1/dsigma; g is linear in S3 and S1 at fixed psi_m, so
  // dr/dsigma = dg/dS3 d2S3 + dg/dS1 d2S1 + (dS3 + dS1)/2 (x) d sin(psi_m)/dsigma
  RankFourTensor dr = dg_dsmax * HSSmoothing::d2SmoothMax(s.eig, s.vec, _delta) +
                      dg_dsmin * HSSmoothing::d2SmoothMin(s.eig, s.vec, _delta);

  // chain rule: d sin(psi_m)/dsigma = d sin(psi_m)/d sin(phi_m) (d sin(phi_m)/dS3 dS3/dsigma
  // + d sin(phi_m)/dS1 dS1/dsigma)
  const Real dsin_psi_m = dSinPsiM(sin_phi_m);
  const RankTwoTensor dsin_psi_m_dstress = dsin_psi_m * (dSinPhiM_dsmax(s.smin, s.smax) * s.dsmax +
                                                         dSinPhiM_dsmin(s.smin, s.smax) * s.dsmin);
  const RankTwoTensor dg_dsin_psi_m = 0.5 * (s.dsmax + s.dsmin);
  dr += dg_dsin_psi_m.outerProduct(dsin_psi_m_dstress);
  return dr;
}
