//* This file is part of the MOOSE framework
//* https://www.mooseframework.org
//*
//* All rights reserved, see COPYRIGHT for full restrictions
//* https://github.com/idaholab/moose/blob/master/COPYRIGHT
//*
//* Licensed under LGPL 2.1, please see LICENSE for details
//* https://www.gnu.org/licenses/lgpl-2.1.html

#pragma once

#include "SolidMechanicsHardeningModel.h"

/**
 * Linear hardening or softening: the parameter is _val_0 for internal parameter <= _intnl_0,
 * _val_res for internal parameter >= _intnl_limit, and varies linearly in between.
 */
class SolidMechanicsHardeningLinear : public SolidMechanicsHardeningModel
{
public:
  static InputParameters validParams();

  SolidMechanicsHardeningLinear(const InputParameters & parameters);

  virtual Real value(Real intnl) const override;

  virtual Real derivative(Real intnl) const override;

  virtual std::string modelName() const override;

private:
  /// The value of the parameter for internal parameter <= _intnl_0
  const Real _val_0;

  /// The value of the parameter for internal parameter >= _intnl_limit
  const Real _val_res;

  /// The internal parameter at which the parameter starts to vary
  const Real _intnl_0;

  /// The internal parameter at which the parameter reaches _val_res
  const Real _intnl_limit;
};
