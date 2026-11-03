/****************************************************************/
/*     REDBACK - Rock mEchanics with Dissipative feedBACKs      */
/*            See LICENSE for full restrictions                 */
/****************************************************************/

#pragma once

#include "SolidMechanicsPlasticModel.h"

/**
 * Cap surface of the Hardening Soil model (PLAXIS Material Models Manual, ch. 6.5), for
 * ComputeMultiPlasticityStress together with SolidMechanicsPlasticHSShear:
 *   F = sqrt(q~^2/M^2 + p^2) - p_p,
 * with q~ the Mohr-Coulomb-shaped deviatoric measure built on smooth extreme principal stresses
 * (HSSmoothing). The flow is associated and normalised so that the plastic multiplier is the
 * increment of the internal parameter, the volumetric cap strain eps_vc; p_p(eps_vc) is the exact
 * integral of the hardening law.
 */
class SolidMechanicsPlasticHSCap : public SolidMechanicsPlasticModel
{
public:
  static InputParameters validParams();
  SolidMechanicsPlasticHSCap(const InputParameters & parameters);

  std::string modelName() const override;

protected:
  // single surface; dr/deps_vc = 0 and dh/deps_vc = 0 are the base-class defaults
  Real yieldFunction(const RankTwoTensor & stress, Real intnl) const override;
  RankTwoTensor dyieldFunction_dstress(const RankTwoTensor & stress, Real intnl) const override;
  Real dyieldFunction_dintnl(const RankTwoTensor & stress, Real intnl) const override;
  RankTwoTensor flowPotential(const RankTwoTensor & stress, Real intnl) const override;
  RankFourTensor dflowPotential_dstress(const RankTwoTensor & stress, Real intnl) const override;
  Real hardPotential(const RankTwoTensor & stress, Real intnl) const override;
  RankTwoTensor dhardPotential_dstress(const RankTwoTensor & stress, Real intnl) const override;

  /// Stress variables of the cap, q~ and p_c, and their gradients
  struct CapState
  {
    /// principal stresses, ascending (tension positive)
    std::vector<Real> eig;
    /// eigenvectors in columns
    RankTwoTensor vec;
    /// q~ and dq~/dsigma
    Real qt;
    RankTwoTensor dqt;
    /// p_c = max(-tr/3, 0) and dp_c/dsigma
    Real pc;
    RankTwoTensor dpc;
  };
  /// stress variables at this stress
  CapState capState(const RankTwoTensor & stress) const;
  /// preconsolidation pressure p_p at the cap strain intnl (Eqn 6-27 integrated exactly)
  Real preconsolidation(Real intnl) const;
  /// d p_p / d eps_vc
  Real dPreconsolidation(Real intnl) const;
  /// denominator p^ = max(p_c, w) of the flow direction
  Real flowDenominator(Real pc) const;
  /// d p^ / d p_c
  Real dFlowDenominator(Real pc) const;

  /// aspect ratio M of the cap ellipse in the (p', q~) plane
  const Real _m_cap;
  /// q~ = -sigma'_1 - (a - 1) sigma'_2 + a sigma'_3, a = (3 + sin(phi)) / (3 - sin(phi))
  const Real _a;
  const Real _p_ref;
  const Real _m;
  const Real _c_cos_phi;
  const Real _sin_phi;
  /// H = (Ks/Kc - 1) / Ks_ref = beta / p_ref (1 / stress)
  const Real _h_cap;
  /// initial preconsolidation pressure
  const Real _pp0;
  /// smoothing length of the extreme principal stresses
  const Real _delta;
  /// floor w of the flow-direction denominator
  const Real _w;
};
