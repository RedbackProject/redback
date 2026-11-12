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
 * Strength parameter of the shear strength reduction method: it does not depend on the
 * internal parameter, and is divided by the strength reduction factor F = 1 + t, where t is
 * the simulation time. A cohesion c becomes c / F. A friction or dilation angle phi becomes
 * atan(tan(phi) / F) when reduce_tangent is set, so that c and tan(phi) are reduced by the
 * same factor.
 */
class SolidMechanicsHardeningTime : public SolidMechanicsHardeningModel
{
public:
  static InputParameters validParams();

  SolidMechanicsHardeningTime(const InputParameters & parameters);

  virtual Real value(Real intnl) const override;

  virtual Real derivative(Real intnl) const override;

  virtual std::string modelName() const override;

private:
  /// The value of the parameter at t = 0 (in radians for an angle)
  const Real _val;

  /// Whether the parameter is an angle, of which the tangent is reduced
  const bool _reduce_tangent;
};
