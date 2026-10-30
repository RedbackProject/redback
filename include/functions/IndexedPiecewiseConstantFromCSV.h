#pragma once
#include "PiecewiseConstantFromCSV.h"
#include "IndexedPropertyReadFile.h"

class IndexedPiecewiseConstantFromCSV : public PiecewiseConstantFromCSV
{
public:
  static InputParameters validParams();
  IndexedPiecewiseConstantFromCSV(const InputParameters & parameters);
  Real value(Real t, const Point & point) const override;
  Real elementValue(const Elem & elem) const;
  bool hasElementMapping() const;
  using PiecewiseConstantFromCSV::value;
protected:
  void initialSetup() override;
  const IndexedPropertyReadFile * _indexed_reader = nullptr;
};
