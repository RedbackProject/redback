/****************************************************************/
/*     REDBACK - Rock mEchanics with Dissipative feedBACKs      */
/*            See LICENSE for full restrictions                 */
/****************************************************************/

#pragma once

#include "ComputeHSElasticityTensor.h"

/**
 * Isotropic elasticity tensor of the HSsmall model (Benz 2007; PLAXIS Material Models Manual,
 * ch. 7): the shear modulus degrades from G0 with the Hardin-Drnevich law in the shear strain
 * since the last reversal (strain history tensor of Benz), down to G_ur. The modulus of a step is
 * the secant of the stress-strain curve over the strain increment. Also computes the small-strain
 * stiffness multiplier G_m used by ComputeHSSmallMultiPlasticityStress.
 */
class ComputeHSSmallElasticityTensor : public ComputeHSElasticityTensor
{
public:
  static InputParameters validParams();
  ComputeHSSmallElasticityTensor(const InputParameters & parameters);

protected:
  void initQpStatefulProperties() override;
  void computeQpElasticityTensor() override;

  /// strain history after the current increment and the shear strains it gives
  struct HistoryUpdate
  {
    /// history tensor H = H_0 + de (H_0: old history reset in the reversed directions)
    RankTwoTensor history;
    /// gamma_hist before (projection of H_0 on de) and after (projection of H) the increment
    Real g0;
    Real g1;
  };
  /// history update for the current strain increment (Eqn 7-4, 7-5)
  HistoryUpdate historyUpdate() const;
  /// small-strain increment from the displacements at the current qp
  RankTwoTensor strainIncrement() const;

  /// Hardin-Drnevich curve tau(gamma) = G0 gamma / (1 + a gamma / gamma_r) at p_ref, with the
  /// G_ur cut-off at gamma_cut
  struct ShearCurve
  {
    /// threshold shear strain gamma_r
    Real gamma_r;
    /// cut-off shear strain where G_t = G_ur
    Real gamma_cut;
    /// tau(gamma_cut) at p_ref
    Real tau_cut;
  };
  /// the curve with threshold shear strain gamma_r
  ShearCurve shearCurve(Real gamma_r) const;
  /// reference shear stress tau(gamma) at p_ref
  Real tauRef(const ShearCurve & c, Real gamma) const;
  /// reference tangent shear modulus G_t(gamma) at p_ref
  Real tangentRef(const ShearCurve & c, Real gamma) const;
  /// reference secant shear modulus over [g0, g1] at p_ref
  Real secantShearModulusRef(const ShearCurve & c, Real g0, Real g1) const;

  /// reference small-strain and unloading/reloading shear moduli (at p_ref)
  const Real _g0_ref;
  const Real _gur_ref;
  /// curve of the elastic stiffness, gamma_r = masing_factor * gamma_07
  const ShearCurve _reloading;
  /// virgin loading curve, gamma_r = gamma_07, for the stiffness multiplier
  const ShearCurve _virgin;

  /// displacements (current and old values and gradients)
  const unsigned int _ndisp;
  std::vector<const VariableValue *> _disp;
  std::vector<const VariableValue *> _disp_old;
  std::vector<const VariableGradient *> _grad_disp;
  std::vector<const VariableGradient *> _grad_disp_old;

  /// deviatoric strain history tensor H
  MaterialProperty<RankTwoTensor> & _history;
  const MaterialProperty<RankTwoTensor> & _history_old;
  /// gamma_hist at the end of the increment and shear modulus used (outputs)
  MaterialProperty<Real> & _gamma_hist;
  MaterialProperty<Real> & _shear_modulus;
  /// small-strain stiffness multiplier G_m = G_min / G_ur
  MaterialProperty<Real> & _stiffness_multiplier;
  const MaterialProperty<Real> & _stiffness_multiplier_old;
};
