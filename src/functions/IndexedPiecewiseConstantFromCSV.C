#include "IndexedPiecewiseConstantFromCSV.h"

registerMooseObject("RedbackApp", IndexedPiecewiseConstantFromCSV);

InputParameters
IndexedPiecewiseConstantFromCSV::validParams()
{
  return PiecewiseConstantFromCSV::validParams();
}

IndexedPiecewiseConstantFromCSV::IndexedPiecewiseConstantFromCSV(const InputParameters & parameters)
  : PiecewiseConstantFromCSV(parameters)
{
}

void
IndexedPiecewiseConstantFromCSV::initialSetup()
{
  PiecewiseConstantFromCSV::initialSetup();
  _indexed_reader = &getUserObject<IndexedPropertyReadFile>("read_prop_user_object");
}

Real
IndexedPiecewiseConstantFromCSV::value(Real, const Point & point) const
{
  return _indexed_reader->indexedValue(point, _column_number);
}

Real
IndexedPiecewiseConstantFromCSV::elementValue(const Elem & elem) const
{
  return _indexed_reader->elementValue(elem, _column_number);
}

bool
IndexedPiecewiseConstantFromCSV::hasElementMapping() const
{
  return _indexed_reader->hasElementMapping();
}
