/****************************************************************/
/*     REDBACK - Rock mEchanics with Dissipative feedBACKs      */
/*            See LICENSE for full restrictions                 */
/****************************************************************/

#include "SolidMechanicsPlasticHSCap.h"
#include "HSSmoothing.h"
#include "RankFourTensor.h"
#include "libmesh/utility.h"

registerMooseObject("RedbackApp", SolidMechanicsPlasticHSCap);

InputParameters
SolidMechanicsPlasticHSCap::validParams()
{
  InputParameters params = SolidMechanicsPlasticModel::validParams();
  params.addClassDescription(
      "Cap surface of the Hardening Soil model, with associated flow and volumetric hardening, "
      "for ComputeMultiPlasticityStress.");
  params.addRequiredRangeCheckedParam<Real>(
      "M", "M>0", "Aspect ratio of the cap ellipse in the (p, q~) plane");
  params.addRangeCheckedParam<Real>(
      "Ks_over_Kc",
      "Ks_over_Kc>1",
      "Ratio of the bulk moduli in unloading and in primary isotropic compression. Needs Eur_ref "
      "and nu_ur. Give either Ks_over_Kc or beta");
  params.addRangeCheckedParam<Real>(
      "Eur_ref",
      "Eur_ref>0",
      "Unloading/reloading Young's modulus at p_ref (stress), as in the elasticity tensor. Only "
      "with Ks_over_Kc");
  params.addRangeCheckedParam<Real>(
      "nu_ur", "nu_ur>-1 & nu_ur<0.5", "Unloading/reloading Poisson's ratio. Only with Ks_over_Kc");
  params.addRangeCheckedParam<Real>(
      "beta",
      "beta>0",
      "Cap hardening parameter beta = (Ks/Kc - 1) p_ref / Ks_ref (dimensionless). Give either "
      "beta or Ks_over_Kc");
  params.addRequiredRangeCheckedParam<Real>("p_ref", "p_ref>0", "Reference pressure (stress)");
  params.addRequiredRangeCheckedParam<Real>(
      "m", "m>=0 & m<=1", "Power m of the stress dependency (same as the shear surface)");
  params.addRangeCheckedParam<Real>("cohesion", 0.0, "cohesion>=0", "Effective cohesion (stress)");
  params.addRequiredRangeCheckedParam<Real>(
      "friction_angle",
      "friction_angle>=0 & friction_angle<90",
      "Effective friction angle (degrees), for the shape of q~ and the hardening law");
  params.addRangeCheckedParam<Real>(
      "pp0",
      "pp0>0",
      "Initial preconsolidation pressure (stress, compression positive). Default 1e-2 p_ref");
  params.addRangeCheckedParam<Real>(
      "edge_smoothing",
      "edge_smoothing>0",
      "Smoothing length of the extreme principal stresses (stress). Default 1e-3 p_ref");
  return params;
}

SolidMechanicsPlasticHSCap::SolidMechanicsPlasticHSCap(const InputParameters & parameters)
  : SolidMechanicsPlasticModel(parameters),
    _m_cap(getParam<Real>("M")),
    _a((3.0 + std::sin(getParam<Real>("friction_angle") * libMesh::pi / 180.0)) /
       (3.0 - std::sin(getParam<Real>("friction_angle") * libMesh::pi / 180.0))),
    _p_ref(getParam<Real>("p_ref")),
    _m(getParam<Real>("m")),
    _c_cos_phi(getParam<Real>("cohesion") *
               std::cos(getParam<Real>("friction_angle") * libMesh::pi / 180.0)),
    _sin_phi(std::sin(getParam<Real>("friction_angle") * libMesh::pi / 180.0)),
    _h_cap(isParamValid("beta")
               ? getParam<Real>("beta") / _p_ref
               : (isParamValid("Ks_over_Kc") && isParamValid("Eur_ref") && isParamValid("nu_ur")
                      ? (getParam<Real>("Ks_over_Kc") - 1.0) * 3.0 *
                            (1.0 - 2.0 * getParam<Real>("nu_ur")) / getParam<Real>("Eur_ref")
                      : 0.0)),
    // Default pp0 > 0: for c = 0, B(0) = 0, so pp0 = 0 would leave no elastic domain
    // (F = p_eq >= 0 everywhere) and zero hardening, dp_p/deps_vc = (B/B_ref)^m / H = 0
    // (p_p stays 0 for m = 1). 1e-2 p_ref (1 kPa for p_ref = 100 kPa) is meant for tests
    // starting from zero stress.
    _pp0(isParamValid("pp0") ? getParam<Real>("pp0") : 1e-2 * _p_ref),
    _delta(isParamValid("edge_smoothing") ? getParam<Real>("edge_smoothing") : 1e-3 * _p_ref),
    // floor of the flow-direction denominator: bounds r as p_c -> 0, and only acts at near-tensile
    // mean stress p_c < w (1 kPa for p_ref = 100 kPa), far below the stresses of a cap loading
    _w(1e-2 * _p_ref)
{
  const bool ks = isParamValid("Ks_over_Kc");
  if (ks == isParamValid("beta"))
    paramError("Ks_over_Kc", "give exactly one of Ks_over_Kc and beta");
  if (ks && !(isParamValid("Eur_ref") && isParamValid("nu_ur")))
    paramError("Ks_over_Kc", "needs Eur_ref and nu_ur");
  if (!ks && (isParamValid("Eur_ref") || isParamValid("nu_ur")))
    paramError("beta", "Eur_ref and nu_ur are only used with Ks_over_Kc");
  if (_c_cos_phi + _p_ref * _sin_phi <= 0.0)
    paramError("friction_angle", "cohesion and friction_angle cannot both be zero");
}

std::string
SolidMechanicsPlasticHSCap::modelName() const
{
  return "HSCap";
}

SolidMechanicsPlasticHSCap::CapState
SolidMechanicsPlasticHSCap::capState(const RankTwoTensor & stress) const
{
  const RankTwoTensor identity(RankTwoTensor::initIdentity);
  CapState s;
  stress.symmetricEigenvaluesEigenvectors(s.eig, s.vec);

  // q~ = -S1 - (a - 1) (tr - S1 - S3) + a S3, linear in S1, S3 and tr
  const Real tr = stress.trace();
  s.qt = (_a - 2.0) * HSSmoothing::smoothMin(s.eig, _delta) +
         (2.0 * _a - 1.0) * HSSmoothing::smoothMax(s.eig, _delta) - (_a - 1.0) * tr;
  s.dqt = (_a - 2.0) * HSSmoothing::dSmoothMin(s.eig, s.vec, _delta) +
          (2.0 * _a - 1.0) * HSSmoothing::dSmoothMax(s.eig, s.vec, _delta) - (_a - 1.0) * identity;

  // p_c = max(-tr/3, 0)
  s.pc = std::max(-tr / 3.0, 0.0);
  s.dpc = s.pc > 0.0 ? RankTwoTensor(-identity / 3.0) : RankTwoTensor();
  return s;
}

Real
SolidMechanicsPlasticHSCap::preconsolidation(Real intnl) const
{
  // exact integral of d eps_vc = H (B(p_p) / B(p_ref))^-m d p_p, B(x) = c cos(phi) + x sin(phi)
  if (_sin_phi == 0.0 || _m == 0.0)
    return _pp0 + intnl / _h_cap;
  const Real b_ref = _c_cos_phi + _p_ref * _sin_phi;
  const Real b0 = _c_cos_phi + _pp0 * _sin_phi;
  Real b;
  if (_m == 1.0)
    b = b0 * std::exp(_sin_phi * intnl / (_h_cap * b_ref));
  else
  {
    const Real base =
        std::pow(b0, 1.0 - _m) + (1.0 - _m) * _sin_phi * intnl / (_h_cap * std::pow(b_ref, _m));
    b = base > 0.0 ? std::pow(base, 1.0 / (1.0 - _m)) : 0.0;
  }
  return (b - _c_cos_phi) / _sin_phi;
}

Real
SolidMechanicsPlasticHSCap::dPreconsolidation(Real intnl) const
{
  // d p_p / d eps_vc = (B(p_p) / B(p_ref))^m / H (Eqn 6-27 inverted)
  const Real b_ref = _c_cos_phi + _p_ref * _sin_phi;
  const Real b = _c_cos_phi + preconsolidation(intnl) * _sin_phi;
  return std::pow(b / b_ref, _m) / _h_cap;
}

Real
SolidMechanicsPlasticHSCap::flowDenominator(Real pc) const
{
  return std::max(pc, _w);
}

Real
SolidMechanicsPlasticHSCap::dFlowDenominator(Real pc) const
{
  return pc > _w ? 1.0 : 0.0;
}

Real
SolidMechanicsPlasticHSCap::yieldFunction(const RankTwoTensor & stress, Real intnl) const
{
  // F = p_eq - p_p, p_eq = sqrt(q~^2/M^2 + p_c^2)
  const CapState s = capState(stress);
  return std::sqrt(Utility::pow<2>(s.qt / _m_cap) + s.pc * s.pc) - preconsolidation(intnl);
}

RankTwoTensor
SolidMechanicsPlasticHSCap::dyieldFunction_dstress(const RankTwoTensor & stress,
                                                   Real /*intnl*/) const
{
  const CapState s = capState(stress);
  const Real peq = std::sqrt(Utility::pow<2>(s.qt / _m_cap) + s.pc * s.pc);
  // p_eq has no gradient at the origin, where F = -p_p < 0 (elastic)
  if (peq == 0.0)
    return RankTwoTensor();
  // dF/dsigma = (q~ dq~/dsigma / M^2 + p_c dp_c/dsigma) / p_eq
  return (s.qt / Utility::pow<2>(_m_cap) * s.dqt + s.pc * s.dpc) / peq;
}

Real
SolidMechanicsPlasticHSCap::dyieldFunction_dintnl(const RankTwoTensor & /*stress*/,
                                                  Real intnl) const
{
  return -dPreconsolidation(intnl);
}

RankTwoTensor
SolidMechanicsPlasticHSCap::flowPotential(const RankTwoTensor & stress, Real /*intnl*/) const
{
  // r = N / p^, N = q~ dq~/dsigma / M^2 + p_c dp_c/dsigma, parallel to dF/dsigma (associated)
  const CapState s = capState(stress);
  return (s.qt / Utility::pow<2>(_m_cap) * s.dqt + s.pc * s.dpc) / flowDenominator(s.pc);
}

RankFourTensor
SolidMechanicsPlasticHSCap::dflowPotential_dstress(const RankTwoTensor & stress,
                                                   Real /*intnl*/) const
{
  const CapState s = capState(stress);
  const Real m2 = Utility::pow<2>(_m_cap);
  const Real phat = flowDenominator(s.pc);
  const RankTwoTensor n = s.qt / m2 * s.dqt + s.pc * s.dpc;

  // dN/dsigma = (dq~ (x) dq~ + q~ d2q~) / M^2 + dp_c (x) dp_c (d2p_c = 0), with
  // d2q~ = (a - 2) d2S1 + (2a - 1) d2S3 (q~ is linear in S1, S3 and tr)
  const RankFourTensor d2qt = (_a - 2.0) * HSSmoothing::d2SmoothMin(s.eig, s.vec, _delta) +
                              (2.0 * _a - 1.0) * HSSmoothing::d2SmoothMax(s.eig, s.vec, _delta);
  const RankFourTensor dn =
      (s.dqt.outerProduct(s.dqt) + s.qt * d2qt) / m2 + s.dpc.outerProduct(s.dpc);

  // r = N / p^: dr = dN / p^ - N (x) dp^ / p^2, dp^ = p^'(p_c) dp_c
  return dn / phat - n.outerProduct(s.dpc) * (dFlowDenominator(s.pc) / (phat * phat));
}

Real
SolidMechanicsPlasticHSCap::hardPotential(const RankTwoTensor & stress, Real /*intnl*/) const
{
  // h = tr(r) = -p_c / p^ (tr(dq~/dsigma) = 0): d eps_vc = -lambda h = -tr(d eps^p)
  const CapState s = capState(stress);
  return -s.pc / flowDenominator(s.pc);
}

RankTwoTensor
SolidMechanicsPlasticHSCap::dhardPotential_dstress(const RankTwoTensor & stress,
                                                   Real /*intnl*/) const
{
  // d(-p_c / p^) = -(1 - p_c p^' / p^) / p^ dp_c: zero for p_c > w, where h = -1
  const CapState s = capState(stress);
  const Real phat = flowDenominator(s.pc);
  return -(1.0 - s.pc * dFlowDenominator(s.pc) / phat) / phat * s.dpc;
}
