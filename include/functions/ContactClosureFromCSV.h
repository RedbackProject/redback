#pragma once
#include "Function.h"
#include "KDTree.h"

/** Exact centroid lookup; never extrapolates contact state to another element. */
class ContactClosureFromCSV : public Function
{
public:
  static InputParameters validParams();
  ContactClosureFromCSV(const InputParameters & parameters);
  Real value(Real t, const Point & p) const override;
private:
  std::vector<Point> _centres;
  std::vector<Real> _closures;
  std::unique_ptr<KDTree> _index;
  const Real _tolerance;
};
