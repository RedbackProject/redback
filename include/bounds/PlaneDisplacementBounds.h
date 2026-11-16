#pragma once
#include "BoundsBase.h"
class Function;
/** Nodal displacement bound enforcing x_component + u <=/>= plane(t). */
class PlaneDisplacementBounds : public BoundsBase
{
public:
  static InputParameters validParams();
  PlaneDisplacementBounds(const InputParameters & parameters);
protected:
  Real getBound() override;
  const Function & _plane;
  const unsigned int _component;
};
