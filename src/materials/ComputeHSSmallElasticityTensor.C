/****************************************************************/
/*     REDBACK - Rock mEchanics with Dissipative feedBACKs      */
/*            See LICENSE for full restrictions                 */
/****************************************************************/

#include "ComputeHSSmallElasticityTensor.h"
#include "SubProblem.h"

registerMooseObject("RedbackApp", ComputeHSSmallElasticityTensor);

namespace
{
/// Hardin-Drnevich coefficient of Santos & Correia (G_s = 0.722 G0 at gamma_07)
const Real a_hd = 0.385;
} // namespace

InputParameters
ComputeHSSmallElasticityTensor::validParams()
{
  InputParameters params = ComputeHSElasticityTensor::validParams();
  params.addClassDescription(
      "Isotropic elasticity tensor of the HSsmall model: the shear modulus degrades from G0 "
      "with the shear strain since the last reversal, down to G_ur.");
  params.addRequiredRangeCheckedParam<Real>(
      "G0_ref", "G0_ref>0", "Small-strain shear modulus G0^ref at p_ref (stress)");
  params.addRequiredRangeCheckedParam<Real>(
      "gamma_07",
      "gamma_07>0",
      "Threshold shear strain at which the secant shear modulus is 0.722 G0");
  params.addRangeCheckedParam<Real>(
      "masing_factor",
      2.0,
      "masing_factor>0",
      "Factor on gamma_07 in the degradation law of the elasticity (Masing's rule: 2 for "
      "unloading and reloading)");
  params.addRequiredCoupledVar("displacements",
                               "Displacements, used for the strain increment of the history");
  return params;
}

ComputeHSSmallElasticityTensor::ComputeHSSmallElasticityTensor(const InputParameters & parameters)
  : ComputeHSElasticityTensor(parameters),
    _g0_ref(getParam<Real>("G0_ref")),
    _gur_ref(_eur_ref / (2.0 * (1.0 + _nu_ur))),
    _reloading(shearCurve(getParam<Real>("masing_factor") * getParam<Real>("gamma_07"))),
    _virgin(shearCurve(getParam<Real>("gamma_07"))),
    _ndisp(coupledComponents("displacements")),
    _disp(coupledValues("displacements")),
    _disp_old(coupledValuesOld("displacements")),
    _grad_disp(coupledGradients("displacements")),
    _grad_disp_old(coupledGradientsOld("displacements")),
    _history(declareProperty<RankTwoTensor>(_base_name + "hs_strain_history")),
    _history_old(getMaterialPropertyOld<RankTwoTensor>(_base_name + "hs_strain_history")),
    _gamma_hist(declareProperty<Real>(_base_name + "hs_gamma_hist")),
    _shear_modulus(declareProperty<Real>(_base_name + "hs_shear_modulus")),
    _stiffness_multiplier(declareProperty<Real>(_base_name + "hs_stiffness_multiplier")),
    _stiffness_multiplier_old(getMaterialPropertyOld<Real>(_base_name + "hs_stiffness_multiplier"))
{
  if (_g0_ref < _gur_ref)
    paramError("G0_ref", "must not be smaller than G_ur^ref = Eur_ref / (2 (1 + nu_ur))");
  if (_ndisp != _mesh.dimension())
    paramError("displacements", "the number of displacements must equal the mesh dimension");
  if (_coord_sys == Moose::COORD_RSPHERICAL)
    mooseError(name(), ": spherical coordinates are not supported");
}

void
ComputeHSSmallElasticityTensor::initQpStatefulProperties()
{
  // the strain history starts from zero
  _history[_qp].zero();
  _gamma_hist[_qp] = 0.0;
  _shear_modulus[_qp] = 0.0;
  // no shear strain yet: G_min = G0
  _stiffness_multiplier[_qp] = _g0_ref / _gur_ref;
}

RankTwoTensor
ComputeHSSmallElasticityTensor::strainIncrement() const
{
  RankTwoTensor dgrad;
  for (const auto i : make_range(_ndisp))
    for (const auto j : make_range(3))
      dgrad(i, j) = (*_grad_disp[i])[_qp](j) - (*_grad_disp_old[i])[_qp](j);

  if (_coord_sys == Moose::COORD_RZ)
  {
    const unsigned int r = _subproblem.getAxisymmetricRadialCoord();
    if (!MooseUtils::absoluteFuzzyEqual(_q_point[_qp](r), 0.0))
      dgrad(2, 2) = ((*_disp[r])[_qp] - (*_disp_old[r])[_qp]) / _q_point[_qp](r);
  }
  // 2D Cartesian: plane strain (zero out-of-plane increment)
  return 0.5 * (dgrad + dgrad.transpose());
}

ComputeHSSmallElasticityTensor::ShearCurve
ComputeHSSmallElasticityTensor::shearCurve(Real gamma_r) const
{
  ShearCurve c;
  c.gamma_r = gamma_r;
  c.gamma_cut = gamma_r / a_hd * (std::sqrt(_g0_ref / _gur_ref) - 1.0);
  c.tau_cut = _g0_ref * c.gamma_cut / (1.0 + a_hd * c.gamma_cut / gamma_r);
  return c;
}

Real
ComputeHSSmallElasticityTensor::tauRef(const ShearCurve & c, Real gamma) const
{
  if (gamma <= c.gamma_cut)
    return _g0_ref * gamma / (1.0 + a_hd * gamma / c.gamma_r);
  return c.tau_cut + _gur_ref * (gamma - c.gamma_cut);
}

Real
ComputeHSSmallElasticityTensor::tangentRef(const ShearCurve & c, Real gamma) const
{
  if (gamma >= c.gamma_cut)
    return _gur_ref;
  return _g0_ref / Utility::pow<2>(1.0 + a_hd * gamma / c.gamma_r);
}

Real
ComputeHSSmallElasticityTensor::secantShearModulusRef(const ShearCurve & c, Real g0, Real g1) const
{
  // below 1e-10 gamma_r the quotient loses its digits to cancellation: the midpoint tangent
  // differs from it by less than 1e-20 relative
  if (std::abs(g1 - g0) > 1e-10 * c.gamma_r)
    return (tauRef(c, g1) - tauRef(c, g0)) / (g1 - g0);
  return tangentRef(c, 0.5 * (g0 + g1));
}

ComputeHSSmallElasticityTensor::HistoryUpdate
ComputeHSSmallElasticityTensor::historyUpdate() const
{
  const RankTwoTensor de = strainIncrement().deviatoric();
  const Real de_norm = de.L2norm();
  const RankTwoTensor & h_old = _history_old[_qp];
  HistoryUpdate u;

  // an increment below 1e-10 gamma_r changes tau by less than 1e-10 relative and has no reliable
  // direction: keep the history (sqrt(3/2) |H| is the projection of H on itself)
  if (de_norm <= 1e-10 * _reloading.gamma_r)
  {
    u.history = h_old;
    u.g0 = u.g1 = std::sqrt(1.5) * h_old.L2norm();
    return u;
  }

  // reversal check in the principal frame of the increment; components below 1e-8 |de| are
  // round-off (e.g. out of plane in simple shear) and are not tested
  std::vector<Real> d;
  RankTwoTensor n; // eigenvectors in columns
  de.symmetricEigenvaluesEigenvectors(d, n);
  RankTwoTensor keep; // projector on the non-reversed directions
  for (const auto k : make_range(3))
  {
    const RealVectorValue nk = n.column(k);
    const bool reversed = std::abs(d[k]) > 1e-8 * de_norm && d[k] * (nk * (h_old * nk)) < 0.0;
    if (!reversed)
      keep += RankTwoTensor::outerProduct(nk, nk);
  }
  const RankTwoTensor h0 = keep * h_old * keep;
  u.history = h0 + de;
  // history projected on the increment before and after it (Eqn 7-5)
  u.g0 = std::sqrt(3.0) * (h0 * de).L2norm() / de_norm;
  u.g1 = std::sqrt(3.0) * (u.history * de).L2norm() / de_norm;
  return u;
}

void
ComputeHSSmallElasticityTensor::computeQpElasticityTensor()
{
  const HistoryUpdate u = historyUpdate();
  _history[_qp] = u.history;
  _gamma_hist[_qp] = u.g1;
  _shear_modulus[_qp] = stressLevelFactor() * secantShearModulusRef(_reloading, u.g0, u.g1);
  fillElasticityTensor(2.0 * (1.0 + _nu_ur) * _shear_modulus[_qp]);

  // Benz Eqn 6.13: minimum modulus of a step on the virgin curve (f cancels in the ratio)
  _stiffness_multiplier[_qp] = std::min(_stiffness_multiplier_old[_qp],
                                        secantShearModulusRef(_virgin, u.g0, u.g1) / _gur_ref);
}
