//* This file is part of the MOOSE framework
//* https://www.mooseframework.org
//*
//* All rights reserved, see COPYRIGHT for full restrictions
//* https://github.com/idaholab/moose/blob/master/COPYRIGHT
//*
//* Licensed under LGPL 2.1, please see LICENSE for details
//* https://www.gnu.org/licenses/lgpl-2.1.html

#include "SolidMechanicsHardeningTime.h"

registerMooseObject("RedbackApp", SolidMechanicsHardeningTime);

InputParameters
SolidMechanicsHardeningTime::validParams()
{
  InputParameters params = SolidMechanicsHardeningModel::validParams();
  params.addParam<Real>("value",
                        1.0,
                        "The value of the parameter at time t = 0, for all internal parameter.  "
                        "It is divided by the strength reduction factor F = 1 + t.");
  params.addParam<bool>("convert_to_radians",
                        false,
                        "If true, the value you entered will be "
                        "multiplied by Pi/180 before passing to the "
                        "Plasticity algorithms");
  params.addParam<bool>("reduce_tangent",
                        false,
                        "If true, the value is an angle and its tangent, instead of the angle "
                        "itself, is divided by F.  Use it for friction and dilation angles.");
  params.addClassDescription("No hardening - the parameter is divided by the strength reduction "
                             "factor F = 1 + t of the shear strength reduction method");
  return params;
}

SolidMechanicsHardeningTime::SolidMechanicsHardeningTime(const InputParameters & parameters)
  : SolidMechanicsHardeningModel(parameters),
    _val(getParam<bool>("convert_to_radians") ? getParam<Real>("value") * libMesh::pi / 180.0
                                              : getParam<Real>("value")),
    _reduce_tangent(getParam<bool>("reduce_tangent"))
{
}

Real
SolidMechanicsHardeningTime::value(Real /*intnl*/) const
{
  const Real reduction_factor = 1.0 + _t;
  if (_reduce_tangent)
    return std::atan(std::tan(_val) / reduction_factor);
  return _val / reduction_factor;
}

Real
SolidMechanicsHardeningTime::derivative(Real /*intnl*/) const
{
  return 0.0;
}

std::string
SolidMechanicsHardeningTime::modelName() const
{
  return "ConstantTime";
}
