/****************************************************************/
/*     REDBACK - Rock mEchanics with Dissipative feedBACKs      */
/*            See LICENSE for full restrictions                 */
/****************************************************************/

#pragma once

#include "ComputeElasticityTensorBase.h"

/**
 * Isotropic elasticity tensor of the Cam Clay models: the bulk modulus is proportional to the
 * effective mean pressure of the old stress, K = p' / kappa*, and the Poisson's ratio is
 * constant. kappa* is the slope of the unloading-reloading line in the plane of the volumetric
 * strain and ln(p'). The tensor is constant within a step.
 */
class ComputeCamClayElasticityTensor : public ComputeElasticityTensorBase
{
public:
  static InputParameters validParams();
  ComputeCamClayElasticityTensor(const InputParameters & parameters);

protected:
  void computeQpElasticityTensor() override;

  /// modified swelling index kappa*
  const Real _kappa_star;
  /// Poisson's ratio (constant)
  const Real _nu;
  /// lower limit of the mean pressure p' used in K (compression positive)
  const Real _min_pressure;

  /// old (converged) effective stress, tension positive
  const MaterialProperty<RankTwoTensor> & _stress_old;

  /// bulk modulus actually used in the tensor (output)
  MaterialProperty<Real> & _bulk_modulus;
};
