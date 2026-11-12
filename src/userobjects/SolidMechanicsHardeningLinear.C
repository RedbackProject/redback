//* This file is part of the MOOSE framework
//* https://www.mooseframework.org
//*
//* All rights reserved, see COPYRIGHT for full restrictions
//* https://github.com/idaholab/moose/blob/master/COPYRIGHT
//*
//* Licensed under LGPL 2.1, please see LICENSE for details
//* https://www.gnu.org/licenses/lgpl-2.1.html

#include "SolidMechanicsHardeningLinear.h"

registerMooseObject("RedbackApp", SolidMechanicsHardeningLinear);

InputParameters
SolidMechanicsHardeningLinear::validParams()
{
  InputParameters params = SolidMechanicsHardeningModel::validParams();
  params.addRequiredParam<Real>(
      "value_0", "The value of the parameter for all internal_parameter <= internal_0");
  params.addParam<Real>("value_residual",
                        "The value of the parameter for internal_parameter >= "
                        "internal_limit.  Default = value_0, ie perfect plasticity");
  params.addParam<Real>(
      "internal_0", 0.0, "The value of the internal_parameter when hardening begins");
  params.addParam<Real>("internal_limit",
                        1.0,
                        "The value of the internal_parameter when hardening ends.  The "
                        "parameter varies linearly between (internal_0, value_0) and "
                        "(internal_limit, value_residual)");
  params.addClassDescription("Hardening is linear");
  return params;
}

SolidMechanicsHardeningLinear::SolidMechanicsHardeningLinear(const InputParameters & parameters)
  : SolidMechanicsHardeningModel(parameters),
    _val_0(getParam<Real>("value_0")),
    _val_res(parameters.isParamValid("value_residual") ? getParam<Real>("value_residual") : _val_0),
    _intnl_0(getParam<Real>("internal_0")),
    _intnl_limit(getParam<Real>("internal_limit"))
{
  if (_intnl_limit <= _intnl_0)
    paramError("internal_limit", "internal_limit must be greater than internal_0");
}

Real
SolidMechanicsHardeningLinear::value(Real intnl) const
{
  if (intnl <= _intnl_0)
    return _val_0;
  else if (intnl >= _intnl_limit)
    return _val_res;
  else
    return _val_0 + (_val_res - _val_0) / (_intnl_limit - _intnl_0) * (intnl - _intnl_0);
}

Real
SolidMechanicsHardeningLinear::derivative(Real intnl) const
{
  if (intnl <= _intnl_0 || intnl >= _intnl_limit)
    return 0.0;
  else
    return (_val_res - _val_0) / (_intnl_limit - _intnl_0);
}

std::string
SolidMechanicsHardeningLinear::modelName() const
{
  return "Linear";
}
