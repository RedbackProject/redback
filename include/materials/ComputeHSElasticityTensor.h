/****************************************************************/
/*     REDBACK - Rock mEchanics with Dissipative feedBACKs      */
/*            See LICENSE for full restrictions                 */
/****************************************************************/

#pragma once

#include "ComputeElasticityTensorBase.h"

/**
 * Stress-dependent isotropic elasticity tensor for an incremental stress material such as
 * ComputeMultiPlasticityStress (sigma = sigma_old + C : (d_eps - d_eps_p)):
 *
 *   E_ur = E_ur_ref * f,   f = ((c cos(phi) + s sin(phi)) / (c cos(phi) + p_ref sin(phi)))^m,
 *   nu_ur constant (so the bulk and shear moduli both scale with f).
 *
 * Sign convention. MOOSE stresses are tension positive, as in PLAXIS. sigma'_3 is the minor
 * compressive principal stress, i.e. the algebraically LARGEST eigenvalue of the effective stress
 * tensor. s = -sigma'_3 is the confining pressure (compression positive), floored at
 * min_confining_stress: s = max(-sigma'_3, min_confining_stress). 
 *
 * Approximation: f is evaluated with the OLD (converged) stress, so the stiffness lags one step
 * (forward Euler on dsigma = C(sigma) : deps_e). Within a step C is constant, so the Jacobian of
 * the stress material (built from C) is exact for the elastic part. The time-discretisation error
 * is first order in the step size; it vanishes when sigma'_3 is constant (e.g. drained triaxial
 * unloading/reloading at constant cell pressure).
 *
 * Initial stresses: with ComputeEigenstrainFromInitialStress the old stress is zero in the first
 * step, so C = C(min_confining_stress) during that step and the initial stress is recovered
 * exactly; the first step must not carry any other loading.

 */
class ComputeHSElasticityTensor : public ComputeElasticityTensorBase
{
public:
  static InputParameters validParams();
  ComputeHSElasticityTensor(const InputParameters & parameters);

protected:
  void computeQpElasticityTensor() override;

  /// Stress-level factor f (see class description) at the old stress of the current qp
  Real stressLevelFactor() const;

  /// Young's modulus at the current qp, given the stress-level factor f (HS: E_ur_ref * f)
  virtual Real youngsModulus(Real f);

  /// unloading/reloading Young's modulus and Poisson's ratio at p_ref
  const Real _eur_ref;
  const Real _nu_ur;
  /// reference pressure (positive)
  const Real _p_ref;
  /// power of the stress dependency
  const Real _m;
  /// c cos(phi), sin(phi)
  const Real _c_cos_phi;
  const Real _sin_phi;
  /// lower limit of the confining pressure -sigma'_3 used in f (compression positive)
  const Real _min_confining_stress;

  /// old (converged) effective stress, tension positive
  const MaterialProperty<RankTwoTensor> & _stress_old;

  /// Young's modulus actually used in the tensor (output)
  MaterialProperty<Real> & _youngs_modulus;
};
