//* This file is part of the MOOSE framework
//* https://www.mooseframework.org
//*
//* All rights reserved, see COPYRIGHT for full restrictions
//* https://github.com/idaholab/moose/blob/master/COPYRIGHT
//*
//* Licensed under LGPL 2.1, please see LICENSE for details
//* https://www.gnu.org/licenses/lgpl-2.1.html

#include "SolidMechanicsPlasticModifiedCamClay.h"
#include "SolidMechanicsHardeningModel.h"
#include "RankFourTensor.h"
#include "libmesh/utility.h"

registerMooseObject("RedbackApp", SolidMechanicsPlasticModifiedCamClay);

InputParameters
SolidMechanicsPlasticModifiedCamClay::validParams()
{
  InputParameters params = SolidMechanicsPlasticModel::validParams();
  params.addRequiredRangeCheckedParam<Real>(
      "CSL", "CSL>0", "The slope M of the critical state line in the (p, q) plane.");
  params.addRequiredParam<UserObjectName>(
      "preconsolidation",
      "A SolidMechanicsHardening UserObject that defines the preconsolidation pressure as a "
      "function of the plastic volumetric strain. It is where the yield surface intersects the "
      "mean stress axis in compression, and is negative.");
  params.addRequiredParam<UserObjectName>(
      "tensile_strength",
      "A SolidMechanicsHardening UserObject that defines the tensile strength as a function of "
      "the plastic volumetric strain. It is where the yield surface intersects the mean stress "
      "axis in tension (zero or close to the origin).");
  params.addRangeCheckedParam<Real>(
      "CSL_non_associated",
      "CSL_non_associated>0",
      "The slope of the critical state line used in the plastic potential instead of CSL, for a "
      "non-associated flow. With the square root of three times the shear modulus divided by "
      "the bulk modulus, the plastic stress correction points to the centre of the ellipse in "
      "the (p, q) plane. Default: CSL, i.e. associated flow.");
  params.addClassDescription(
      "(Non) associative Modified Cam Clay (MCC) plasticity with hardening/softening");
  return params;
}

SolidMechanicsPlasticModifiedCamClay::SolidMechanicsPlasticModifiedCamClay(
    const InputParameters & parameters)
  : SolidMechanicsPlasticModel(parameters),
    _M(getParam<Real>("CSL")),
    _p_c(getUserObject<SolidMechanicsHardeningModel>("preconsolidation")),
    _t_s(getUserObject<SolidMechanicsHardeningModel>("tensile_strength")),
    _flow_factor(1.0 / Utility::pow<2>(isParamValid("CSL_non_associated")
                                           ? getParam<Real>("CSL_non_associated")
                                           : _M))
{
}

// The functions below use q^2 = 3 J2, where J2 = stress.secondInvariant() = s:s/2 and s is the
// deviatoric stress, so that they involve no square root and are smooth at q = 0.

Real
SolidMechanicsPlasticModifiedCamClay::yieldFunction(const RankTwoTensor & stress, Real intnl) const
{
  const Real p = stress.trace() / 3.0;
  return 3.0 * stress.secondInvariant() / (_M * _M) +
         (p - _t_s.value(intnl)) * (p - _p_c.value(intnl));
}

RankTwoTensor
SolidMechanicsPlasticModifiedCamClay::dyieldFunction_dstress(const RankTwoTensor & stress,
                                                             Real intnl) const
{
  const Real p = stress.trace() / 3.0;
  return 3.0 / (_M * _M) * stress.dsecondInvariant() +
         (2.0 * p - _t_s.value(intnl) - _p_c.value(intnl)) / 3.0 * stress.dtrace();
}

Real
SolidMechanicsPlasticModifiedCamClay::dyieldFunction_dintnl(const RankTwoTensor & stress,
                                                            Real intnl) const
{
  const Real p = stress.trace() / 3.0;
  return -_t_s.derivative(intnl) * (p - _p_c.value(intnl)) -
         _p_c.derivative(intnl) * (p - _t_s.value(intnl));
}

// The plastic potential is Q = _flow_factor * q^2 + (p - t_s) * (p - p_c), and the flow
// direction is dQ/dstress.

RankTwoTensor
SolidMechanicsPlasticModifiedCamClay::flowPotential(const RankTwoTensor & stress, Real intnl) const
{
  const Real p = stress.trace() / 3.0;
  return 3.0 * _flow_factor * stress.dsecondInvariant() +
         (2.0 * p - _t_s.value(intnl) - _p_c.value(intnl)) / 3.0 * stress.dtrace();
}

RankFourTensor
SolidMechanicsPlasticModifiedCamClay::dflowPotential_dstress(const RankTwoTensor & stress,
                                                             Real /*intnl*/) const
{
  const RankTwoTensor dp = stress.dtrace() / 3.0;
  return 3.0 * _flow_factor * stress.d2secondInvariant() + 2.0 * dp.outerProduct(dp);
}

RankTwoTensor
SolidMechanicsPlasticModifiedCamClay::dflowPotential_dintnl(const RankTwoTensor & stress,
                                                            Real intnl) const
{
  return -(_t_s.derivative(intnl) + _p_c.derivative(intnl)) / 3.0 * stress.dtrace();
}

// ComputeMultiPlasticityStress updates the internal parameter by -(plastic multiplier) * h. With
// h = -tr(dQ/dstress) = -dQ/dp, the internal parameter is the plastic volumetric strain. It
// vanishes on the critical state line p = (p_c + t_s)/2, where there is no hardening.

Real
SolidMechanicsPlasticModifiedCamClay::hardPotential(const RankTwoTensor & stress, Real intnl) const
{
  return _t_s.value(intnl) + _p_c.value(intnl) - 2.0 * stress.trace() / 3.0;
}

RankTwoTensor
SolidMechanicsPlasticModifiedCamClay::dhardPotential_dstress(const RankTwoTensor & stress,
                                                             Real /*intnl*/) const
{
  return -2.0 / 3.0 * stress.dtrace();
}

Real
SolidMechanicsPlasticModifiedCamClay::dhardPotential_dintnl(const RankTwoTensor & /*stress*/,
                                                            Real intnl) const
{
  return _t_s.derivative(intnl) + _p_c.derivative(intnl);
}

std::string
SolidMechanicsPlasticModifiedCamClay::modelName() const
{
  return "ModifiedCamClay";
}
