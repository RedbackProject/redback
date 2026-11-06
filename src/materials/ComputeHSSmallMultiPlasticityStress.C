/****************************************************************/
/*     REDBACK - Rock mEchanics with Dissipative feedBACKs      */
/*            See LICENSE for full restrictions                 */
/****************************************************************/

#include "ComputeHSSmallMultiPlasticityStress.h"
#include "SolidMechanicsPlasticHSShear.h"
#include "SolidMechanicsPlasticHSCap.h"

registerMooseObject("RedbackApp", ComputeHSSmallMultiPlasticityStress);

InputParameters
ComputeHSSmallMultiPlasticityStress::validParams()
{
  InputParameters params = ComputeMultiPlasticityStressInitial::validParams();
  params.addClassDescription(
      "ComputeMultiPlasticityStress with the accelerated hardening of the HSsmall model for "
      "SolidMechanicsPlasticHSShear and SolidMechanicsPlasticHSCap.");
  return params;
}

ComputeHSSmallMultiPlasticityStress::ComputeHSSmallMultiPlasticityStress(
    const InputParameters & parameters)
  : ComputeMultiPlasticityStressInitial(parameters),
    _is_hs(_num_models, false),
    _exponent(0.0),
    _stiffness_multiplier_old(getMaterialPropertyOld<Real>(_base_name + "hs_stiffness_multiplier")),
    _h_i(1.0)
{
  for (const auto model : make_range(_num_models))
  {
    const auto shear = dynamic_cast<const SolidMechanicsPlasticHSShear *>(_f[model]);
    _is_hs[model] = shear || dynamic_cast<const SolidMechanicsPlasticHSCap *>(_f[model]);
    if (!shear)
      continue;
    // Benz Eqn 7.34, E_i = 2 E_50 / (2 - R_f) the initial stiffness of the shear yield function
    const Real ei_ref = 2.0 * shear->e50Ref() / (2.0 - shear->failureRatio());
    const Real exponent = 1.0 + shear->eurRef() / ei_ref;
    if (_exponent > 0.0 && !MooseUtils::absoluteFuzzyEqual(exponent, _exponent))
      paramError("plastic_models",
                 "the SolidMechanicsPlasticHSShear models must have the same E_ur_ref / E_i_ref");
    _exponent = exponent;
  }
  if (_exponent == 0.0)
    paramError("plastic_models",
               "needs a SolidMechanicsPlasticHSShear model (E50_ref, Eur_ref and failure_ratio "
               "define h_i)");
}

void
ComputeHSSmallMultiPlasticityStress::computeQpStress()
{
  _h_i = std::pow(_stiffness_multiplier_old[_qp], _exponent);
  ComputeMultiPlasticityStressInitial::computeQpStress();
}

template <typename T>
void
ComputeHSSmallMultiPlasticityStress::scaleHSModels(const std::vector<bool> & active,
                                                   std::vector<T> & v)
{
  // v holds the entries of the active surfaces, model by model, as assembled by
  // MultiPlasticityRawComponentAssembler
  std::vector<unsigned int> active_surfaces;
  std::size_t begin = 0;
  for (const auto model : make_range(_num_models))
  {
    activeModelSurfaces(model, active, active_surfaces);
    const std::size_t end = begin + active_surfaces.size();
    if (_is_hs[model])
      for (const auto i : make_range(begin, end))
        v[i] *= _h_i;
    begin = end;
  }
}

void
ComputeHSSmallMultiPlasticityStress::hardPotential(const RankTwoTensor & stress,
                                                   const std::vector<Real> & intnl,
                                                   const std::vector<bool> & active,
                                                   std::vector<Real> & h)
{
  ComputeMultiPlasticityStressInitial::hardPotential(stress, intnl, active, h);
  scaleHSModels(active, h);
}

void
ComputeHSSmallMultiPlasticityStress::dhardPotential_dstress(const RankTwoTensor & stress,
                                                            const std::vector<Real> & intnl,
                                                            const std::vector<bool> & active,
                                                            std::vector<RankTwoTensor> & dh_dstress)
{
  ComputeMultiPlasticityStressInitial::dhardPotential_dstress(stress, intnl, active, dh_dstress);
  scaleHSModels(active, dh_dstress);
}

void
ComputeHSSmallMultiPlasticityStress::dhardPotential_dintnl(const RankTwoTensor & stress,
                                                           const std::vector<Real> & intnl,
                                                           const std::vector<bool> & active,
                                                           std::vector<Real> & dh_dintnl)
{
  ComputeMultiPlasticityStressInitial::dhardPotential_dintnl(stress, intnl, active, dh_dintnl);
  scaleHSModels(active, dh_dintnl);
}
