/****************************************************************/
/*     REDBACK - Rock mEchanics with Dissipative feedBACKs      */
/*            See LICENSE for full restrictions                 */
/****************************************************************/

#pragma once

#include "ComputeElasticityTensorBase.h"

/**
 * Isotropic elasticity tensor of the Hardening Soil model: E_ur = E_ur_ref f, with the stress-level
 * factor f = ((c cos(phi) + sigma'_3 sin(phi)) / (c cos(phi) + p_ref sin(phi)))^m of the old
 * stress, and a constant nu_ur. The tensor is constant within a step.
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

  /// Fill the isotropic tensor, the effective stiffness and the Young's modulus output from E and
  /// nu_ur at the current qp
  void fillElasticityTensor(Real E);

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
