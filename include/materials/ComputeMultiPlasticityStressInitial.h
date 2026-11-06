/****************************************************************/
/*     REDBACK - Rock mEchanics with Dissipative feedBACKs      */
/*            See LICENSE for full restrictions                 */
/****************************************************************/

#pragma once

#include "ComputeMultiPlasticityStress.h"

class Function;

/**
 * ComputeMultiPlasticityStress whose stress, elastic strain, plastic strain and internal
 * parameters start from values given by functions of position, instead of zero. The initial stress
 * is used directly as the old stress of the first step, so no eigenstrain is needed to introduce
 * it.
 */
class ComputeMultiPlasticityStressInitial : public ComputeMultiPlasticityStress
{
public:
  static InputParameters validParams();
  ComputeMultiPlasticityStressInitial(const InputParameters & parameters);

protected:
  void initQpStatefulProperties() override;

  /// the 9 functions of the tensor parameter param_name, or none if it is not given
  std::vector<const Function *> tensorFunctions(const std::string & param_name);
  /// the tensor of the functions fcns at the current quadrature point (zero if there are none)
  RankTwoTensor initialTensor(const std::vector<const Function *> & fcns) const;

  /// functions of the initial stress, elastic strain and plastic strain
  const std::vector<const Function *> _initial_stress;
  const std::vector<const Function *> _initial_elastic_strain;
  const std::vector<const Function *> _initial_plastic_strain;
  /// functions of the initial internal parameter of each plastic model, or none
  std::vector<const Function *> _initial_internal;
};
