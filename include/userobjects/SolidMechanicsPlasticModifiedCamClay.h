//* This file is part of the MOOSE framework
//* https://www.mooseframework.org
//*
//* All rights reserved, see COPYRIGHT for full restrictions
//* https://github.com/idaholab/moose/blob/master/COPYRIGHT
//*
//* Licensed under LGPL 2.1, please see LICENSE for details
//* https://www.gnu.org/licenses/lgpl-2.1.html

#pragma once

#include "SolidMechanicsPlasticModel.h"

class SolidMechanicsHardeningModel;

/**
 * Modified Cam Clay plasticity for ComputeMultiPlasticityStress.
 *
 * Stresses are positive in tension. With the mean stress p = tr(stress)/3 and the von Mises
 * stress q = sqrt(3 J2), the yield function is the ellipse
 *   F = q^2 / M^2 + (p - t_s) (p - p_c),
 * which cuts the p axis at the preconsolidation pressure p_c < 0 and at the tensile strength
 * t_s >= 0. See eq. 2.2 of R. I. Borja and S. R. Lee, "Cam-clay plasticity, Part I: Implicit
 * integration of elasto-plastic constitutive relations" (1990), written there for t_s = 0.
 *
 * The plastic potential is the same ellipse with the slope M_g instead of M (eq. 4.2 of the
 * same reference); the flow is associated when M_g = M.
 *
 * The internal parameter is the plastic volumetric strain (positive in dilation). p_c and t_s
 * are hardening models, functions of it.
 */
class SolidMechanicsPlasticModifiedCamClay : public SolidMechanicsPlasticModel
{
public:
  static InputParameters validParams();

  SolidMechanicsPlasticModifiedCamClay(const InputParameters & parameters);

  virtual std::string modelName() const override;

protected:
  virtual Real yieldFunction(const RankTwoTensor & stress, Real intnl) const override;

  virtual RankTwoTensor dyieldFunction_dstress(const RankTwoTensor & stress,
                                               Real intnl) const override;

  virtual Real dyieldFunction_dintnl(const RankTwoTensor & stress, Real intnl) const override;

  virtual RankTwoTensor flowPotential(const RankTwoTensor & stress, Real intnl) const override;

  virtual RankFourTensor dflowPotential_dstress(const RankTwoTensor & stress,
                                                Real intnl) const override;

  virtual RankTwoTensor dflowPotential_dintnl(const RankTwoTensor & stress,
                                              Real intnl) const override;

  virtual Real hardPotential(const RankTwoTensor & stress, Real intnl) const override;

  virtual RankTwoTensor dhardPotential_dstress(const RankTwoTensor & stress,
                                               Real intnl) const override;

  virtual Real dhardPotential_dintnl(const RankTwoTensor & stress, Real intnl) const override;

  /// Slope M of the critical state line in the (p, q) plane
  const Real _M;

  /// Hardening model for the preconsolidation pressure p_c
  const SolidMechanicsHardeningModel & _p_c;

  /// Hardening model for the tensile strength t_s
  const SolidMechanicsHardeningModel & _t_s;

  /// Coefficient 1 / M_g^2 of q^2 in the plastic potential; 1 / M^2 for an associated flow
  const Real _flow_factor;
};
