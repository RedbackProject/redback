/****************************************************************/
/*     REDBACK - Rock mEchanics with Dissipative feedBACKs      */
/*            See LICENSE for full restrictions                 */
/****************************************************************/

#include "ComputeMultiPlasticityStressInitial.h"
#include "Function.h"

registerMooseObject("RedbackApp", ComputeMultiPlasticityStressInitial);

InputParameters
ComputeMultiPlasticityStressInitial::validParams()
{
  InputParameters params = ComputeMultiPlasticityStress::validParams();
  params.addClassDescription("ComputeMultiPlasticityStress with an initial stress, elastic strain, "
                             "plastic strain and internal parameters given by functions.");
  const std::string components = "If provided, there must be 9 of these, corresponding to the xx, "
                                 "yx, zx, xy, yy, zy, xz, yz, zz components respectively. If not "
                                 "provided, all the components are zero";
  params.addParam<std::vector<FunctionName>>(
      "initial_stress", {}, "Functions describing the initial stress. " + components);
  params.addParam<std::vector<FunctionName>>("initial_elastic_strain",
                                             {},
                                             "Functions describing the initial elastic strain. " +
                                                 components);
  params.addParam<std::vector<FunctionName>>("initial_plastic_strain",
                                             {},
                                             "Functions describing the initial plastic strain. " +
                                                 components);
  params.addParam<std::vector<FunctionName>>(
      "initial_internal",
      {},
      "Functions describing the initial internal parameter of each plastic model. If provided, "
      "there must be one per entry of plastic_models, in the same order. If not provided, all the "
      "internal parameters start from zero");
  return params;
}

ComputeMultiPlasticityStressInitial::ComputeMultiPlasticityStressInitial(
    const InputParameters & parameters)
  : ComputeMultiPlasticityStress(parameters),
    _initial_stress(tensorFunctions("initial_stress")),
    _initial_elastic_strain(tensorFunctions("initial_elastic_strain")),
    _initial_plastic_strain(tensorFunctions("initial_plastic_strain"))
{
  const auto & names = getParam<std::vector<FunctionName>>("initial_internal");
  if (names.size() != 0 && names.size() != _num_models)
    paramError("initial_internal", "give either no function or one function per plastic model");
  for (const auto & name : names)
    _initial_internal.push_back(&getFunctionByName(name));
}

std::vector<const Function *>
ComputeMultiPlasticityStressInitial::tensorFunctions(const std::string & param_name)
{
  const auto & names = getParam<std::vector<FunctionName>>(param_name);
  if (names.size() != 0 && names.size() != 9)
    paramError(param_name, "give either no function or 9 functions");
  std::vector<const Function *> fcns;
  for (const auto & name : names)
    fcns.push_back(&getFunctionByName(name));
  return fcns;
}

RankTwoTensor
ComputeMultiPlasticityStressInitial::initialTensor(const std::vector<const Function *> & fcns) const
{
  RankTwoTensor tensor;
  if (fcns.empty())
    return tensor;
  for (const auto i : make_range(3))
    for (const auto j : make_range(3))
      tensor(i, j) = fcns[i * 3 + j]->value(_t, _q_point[_qp]);
  return tensor;
}

void
ComputeMultiPlasticityStressInitial::initQpStatefulProperties()
{
  ComputeMultiPlasticityStress::initQpStatefulProperties();
  _stress[_qp] = initialTensor(_initial_stress);
  _elastic_strain[_qp] = initialTensor(_initial_elastic_strain);
  _plastic_strain[_qp] = initialTensor(_initial_plastic_strain);
  for (const auto model : index_range(_initial_internal))
    _intnl[_qp][model] = _initial_internal[model]->value(_t, _q_point[_qp]);
}
