#pragma once

#include "Function.h"
#include "KDTree.h"

#include <memory>
#include <vector>

class ContactHistoryFromCSV : public Function
{
public:
  static InputParameters validParams();
  ContactHistoryFromCSV(const InputParameters & parameters);

  virtual Real value(Real t, const Point & p) const override;

protected:
  const MooseEnum _field;
  const Real _tolerance;
  std::vector<Point> _centres;
  std::vector<Real> _values;
  std::unique_ptr<KDTree> _index;
};
