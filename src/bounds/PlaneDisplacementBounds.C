#include "PlaneDisplacementBounds.h"
#include "Function.h"
registerMooseObject("RedbackApp", PlaneDisplacementBounds);
InputParameters
PlaneDisplacementBounds::validParams()
{
  auto params = BoundsBase::validParams();
  params.addClassDescription("Frictionless rigid-plane constraint through nodal displacement bounds.");
  params.addRequiredParam<FunctionName>("plane_position", "Plane coordinate as a function of time");
  params.addRangeCheckedParam<unsigned int>("component", 1, "component < 3", "Coordinate component");
  params.set<bool>("use_displaced_mesh") = false;
  return params;
}
PlaneDisplacementBounds::PlaneDisplacementBounds(const InputParameters & parameters)
  : BoundsBase(parameters), _plane(getFunction("plane_position")),
    _component(getParam<unsigned int>("component"))
{
  if (!isNodal()) paramError("variable", "Plane bounds require nodal variables");
  if (getParam<bool>("use_displaced_mesh"))
    paramError("use_displaced_mesh", "Bounds require fixed reference coordinates");
}
Real
PlaneDisplacementBounds::getBound()
{
  return _plane.value(_t, *_current_node) - (*_current_node)(_component);
}
