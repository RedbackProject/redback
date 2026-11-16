#include "TemperedNonlinContactMaterial.h"

#include <algorithm>
#include <cmath>

registerMooseObject("RedbackApp", TemperedNonlinContactMaterial);

InputParameters
TemperedNonlinContactMaterial::validParams()
{
  InputParameters params = TemperedContactMaterial::validParams();
  params.addClassDescription(
      "TemperedContactMaterial with a modulus controlled by absolute current element height, "
      "with optional frictionless initial closure for stress/force transfer across reference resets.");
  params.addRequiredRangeCheckedParam<Real>(
      "reference_element_height",
      "reference_element_height > 0",
      "Fixed physical height below which absolute-height stiffening begins.");
  params.addRangeCheckedParam<Real>(
      "height_stiffening_exponent",
      1.0,
      "height_stiffening_exponent > 0",
      "Exponent p in max(1, (reference_element_height / h_current)^p).");
  return params;
}

TemperedNonlinContactMaterial::TemperedNonlinContactMaterial(
    const InputParameters & parameters)
  : TemperedContactMaterial(parameters),
    _reference_element_height(getParam<Real>("reference_element_height")),
    _height_stiffening_exponent(getParam<Real>("height_stiffening_exponent"))
{
  // The inherited initialized closure is differentiated by the same numerical
  // tangent as the height-dependent modulus. Geometry uses the actual F and
  // h0, never the effective relaxed reference associated with that closure.
}

Real
TemperedNonlinContactMaterial::computePenaltyStiffness(const Real penalty_scale,
                                                       const Real h0) const
{
  const Real height_scale = std::max(
      1.0, std::pow(_reference_element_height / std::max(h0, 1e-12),
                    _height_stiffening_exponent));
  const Real scaled_modulus = penalty_scale * height_scale;
  if (_max_penalty_to_bulk_ratio <= 0.0)
    return scaled_modulus;

  return std::min(scaled_modulus,
                  _max_penalty_to_bulk_ratio * _neighbor_youngs_modulus);
}

Real
TemperedNonlinContactMaterial::computeCurrentPenaltyStiffness(
    const Real penalty_scale, const Real h0, const Real relative_height) const
{
  const Real h_current = h0 * std::max(relative_height, 1e-12);
  const Real height_scale = std::max(
      1.0, std::pow(_reference_element_height / std::max(h_current, 1e-12),
                    _height_stiffening_exponent));
  const Real scaled_modulus = penalty_scale * height_scale;
  if (_max_penalty_to_bulk_ratio <= 0.0)
    return scaled_modulus;

  return std::min(scaled_modulus,
                  _max_penalty_to_bulk_ratio * _neighbor_youngs_modulus);
}

Real
TemperedNonlinContactMaterial::currentPenaltyDerivative(
    Real penalty, Real h0, Real relative_height) const
{
  const Real height = h0 * std::max(relative_height, 1e-12);
  if (height > _reference_element_height || height <= 1e-12 || relative_height <= 1e-12)
    return 0.0;
  const Real uncapped = penalty * std::pow(_reference_element_height / height,
                                          _height_stiffening_exponent);
  const Real cap = _max_penalty_to_bulk_ratio * _neighbor_youngs_modulus;
  if (_max_penalty_to_bulk_ratio > 0.0 && uncapped > cap)
    return 0.0;
  Real derivative = -_height_stiffening_exponent * uncapped / relative_height;
  // Midpoint generalized derivatives agree with symmetric differences at kinks.
  if (height == _reference_element_height)
    derivative *= 0.5;
  if (_max_penalty_to_bulk_ratio > 0.0 && uncapped == cap)
    derivative *= 0.5;
  return derivative;
}
