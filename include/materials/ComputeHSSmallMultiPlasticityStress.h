/****************************************************************/
/*     REDBACK - Rock mEchanics with Dissipative feedBACKs      */
/*            See LICENSE for full restrictions                 */
/****************************************************************/

#pragma once

#include "ComputeMultiPlasticityStressInitial.h"

/**
 * ComputeMultiPlasticityStressInitial with the accelerated hardening of the HSsmall model (Benz
 * 2007, Eqn 7.33-7.34): the hardening potentials of SolidMechanicsPlasticHSShear and
 * SolidMechanicsPlasticHSCap are multiplied by h_i = G_m^(1 + E_ur/E_i), with G_m the stiffness
 * multiplier of ComputeHSSmallElasticityTensor at the previous step.
 */
class ComputeHSSmallMultiPlasticityStress : public ComputeMultiPlasticityStressInitial
{
public:
  static InputParameters validParams();
  ComputeHSSmallMultiPlasticityStress(const InputParameters & parameters);

protected:
  void computeQpStress() override;

  void hardPotential(const RankTwoTensor & stress,
                     const std::vector<Real> & intnl,
                     const std::vector<bool> & active,
                     std::vector<Real> & h) override;
  void dhardPotential_dstress(const RankTwoTensor & stress,
                              const std::vector<Real> & intnl,
                              const std::vector<bool> & active,
                              std::vector<RankTwoTensor> & dh_dstress) override;
  void dhardPotential_dintnl(const RankTwoTensor & stress,
                             const std::vector<Real> & intnl,
                             const std::vector<bool> & active,
                             std::vector<Real> & dh_dintnl) override;

  /// multiply the entries of v (one per active surface) that belong to an HS model by h_i
  template <typename T>
  void scaleHSModels(const std::vector<bool> & active, std::vector<T> & v);

  /// whether each plastic model is an HS shear or cap model (scaled by h_i)
  std::vector<bool> _is_hs;
  /// exponent 1 + E_ur / E_i of h_i
  Real _exponent;
  /// old small-strain stiffness multiplier G_m of the elasticity tensor
  const MaterialProperty<Real> & _stiffness_multiplier_old;
  /// h_i at the current quadrature point
  Real _h_i;
};
