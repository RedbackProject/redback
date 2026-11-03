/****************************************************************/
/*     REDBACK - Rock mEchanics with Dissipative feedBACKs      */
/*            See LICENSE for full restrictions                 */
/****************************************************************/

#pragma once

#include "SolidMechanicsPlasticModel.h"

/**
 * Shear hardening surface of the Hardening Soil model (Schanz et al. 1999; PLAXIS Material Models
 * Manual, ch. 6) with its Mohr-Coulomb failure, for ComputeMultiPlasticityStress:
 *   F = E50 (fbar(q) - min(gamma_p, fbar(q_f))),  fbar = 2/E_i q/(1 - q/q_a) - 2 q/E_ur,
 * with q = S3 - S1 built on smooth extreme principal stresses (HSSmoothing). The flow is
 * non-associated, with Rowe's mobilised dilatancy (or the HSsmall contraction), and the internal
 * parameter gamma_p is incremented by the plastic multiplier. Usually combined with
 * SolidMechanicsPlasticHSCap (plastic_models = 'hs cap').
 */
class SolidMechanicsPlasticHSShear : public SolidMechanicsPlasticModel
{
public:
  static InputParameters validParams();
  SolidMechanicsPlasticHSShear(const InputParameters & parameters);

  std::string modelName() const override;

  /// reference secant stiffness E_50^ref and unloading/reloading stiffness E_ur^ref
  Real e50Ref() const { return _e50_ref; }
  Real eurRef() const { return _eur_ref; }
  /// failure ratio R_f
  Real failureRatio() const { return _rf; }

protected:
  // single surface; dr/dgamma_p = 0 and h = -1 are the base-class defaults
  Real yieldFunction(const RankTwoTensor & stress, Real intnl) const override;
  RankTwoTensor dyieldFunction_dstress(const RankTwoTensor & stress, Real intnl) const override;
  Real dyieldFunction_dintnl(const RankTwoTensor & stress, Real intnl) const override;
  RankTwoTensor flowPotential(const RankTwoTensor & stress, Real intnl) const override;
  RankFourTensor dflowPotential_dstress(const RankTwoTensor & stress, Real intnl) const override;

  /// Stress parameters of the model, the smoothed extreme principal stresses, and their gradients
  struct ShearState
  {
    /// principal stresses, ascending (tension positive)
    std::vector<Real> eig;
    /// eigenvectors in columns
    RankTwoTensor vec;
    /// S3 (smoothed sigma'_3, the largest principal stress) and S1 (smoothed sigma'_1)
    Real smax;
    Real smin;
    /// dS3/dsigma and dS1/dsigma
    RankTwoTensor dsmax;
    RankTwoTensor dsmin;
  };
  /// stress parameters at this stress
  ShearState shearState(const RankTwoTensor & stress) const;

  /// The functions below take the smoothed minor principal stress S3 (tension positive).
  /// Confining pressure sigma_3 = max(-S3, min_confining_stress) (compression > 0)
  Real confiningPressure(Real s3) const;
  /// d sigma_3 / d S3
  Real dConfiningPressure_ds3(Real s3) const;
  /// Secant stiffness E50 at sigma_3
  Real stiffnessE50(Real s3) const;
  /// d E50 / d S3
  Real dStiffnessE50_ds3(Real s3) const;
  /// Asymptotic deviatoric stress q_a = q_f / R_f at sigma_3
  Real strengthQa(Real s3) const;
  /// d q_a / d S3
  Real dStrengthQa_ds3(Real s3) const;
  /// hyperbolic function phi(x) = x/(1-x), continued by its tangent line beyond x*
  Real hyperbola(Real x) const;
  /// d phi / dx
  Real dHyperbola(Real x) const;
  /// mobilised friction sin(phi_m) (Eqn 6-16) from S1 and S3, capped at sin(phi)
  Real sinPhiM(Real smin, Real smax) const;
  /// d sin(phi_m) / d S1
  Real dSinPhiM_dsmin(Real smin, Real smax) const;
  /// d sin(phi_m) / d S3
  Real dSinPhiM_dsmax(Real smin, Real smax) const;
  /// mobilised dilatancy sin(psi_m) (Eqn 6-15, or 7-19 with dilatancy = hssmall) at sin(phi_m) = x
  Real sinPsiM(Real x) const;
  /// d sin(psi_m) / d sin(phi_m)
  Real dSinPsiM(Real x) const;
  /// HSsmall contractive dilatancy (Eqn 7-19 to 7-23) at sin(phi_m) = x
  Real sinPsiContractive(Real x) const;
  /// d sinPsiContractive / d sin(phi_m)
  Real dSinPsiContractive(Real x) const;

  /// moduli at p_ref
  const Real _e50_ref;
  const Real _eur_ref;
  const Real _p_ref;
  const Real _m;
  /// strength parameters
  const Real _c_cos_phi;
  const Real _sin_phi;
  const Real _sin_psi;
  const bool _psi_positive;
  /// sin of the critical state friction angle (Eqn 6-18)
  const Real _sin_phi_cv;
  /// failure ratio R_f = q_f / q_a
  const Real _rf;
  /// lower limit of the confining pressure (compression positive)
  const Real _min_confining_stress;
  /// start x* of the linear continuation of x/(1-x)
  const Real _x_star;
  /// smoothing length of the extreme principal stresses
  const Real _delta;
  /// E50 gamma_p_f / q_a at failure
  const Real _k_fail;
  /// mobilised dilatancy of HSsmall (Li & Dafalias contraction below phi_cv)
  const bool _small_strain_dilatancy;
  /// lower limit of sin(phi_m) in Eqn 7-19 (Eqn 7-23)
  const Real _sin_phi_m_min;
  /// c cos(phi) + p_ref sin(phi): denominator of the stress-level factor of E50
  const Real _shifted_ref;
  /// q_a / (c cos(phi) + sigma_3 sin(phi)) = 2 / ((1 - sin(phi)) R_f)
  const Real _qa_per_shifted;
};
