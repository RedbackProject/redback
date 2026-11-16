#pragma once

#include "Material.h"
#include "Function.h"
#include "IndexedPiecewiseConstantFromCSV.h"
#include "RankTwoTensor.h"
#include <cmath>

/** Function-backed initial tensor, with exact element lookup for mapped CSV data. */
class InitialMaterialTensor
{
public:
  InitialMaterialTensor(Material & owner, const std::string & parameter)
  {
    const auto & names = owner.getParam<std::vector<FunctionName>>(parameter);
    if (!names.empty() && names.size() != 9)
      owner.paramError(parameter,
                       "Supply either zero or nine functions in row-major order: "
                       "xx xy xz yx yy yz zx zy zz.");
    for (const auto & name : names)
      _functions.push_back(&owner.getFunctionByName(name));
  }

  static Real value(const Function & function, Real time, const Point & point, const Elem & elem)
  {
    const auto * indexed = dynamic_cast<const IndexedPiecewiseConstantFromCSV *>(&function);
    return indexed && indexed->hasElementMapping() ? indexed->elementValue(elem)
                                                   : function.value(time, point);
  }

  RankTwoTensor tensor(Real time, const Point & point, const Elem & elem) const
  {
    RankTwoTensor result;
    for (unsigned int i = 0; i < _functions.size(); ++i)
      result(i / 3, i % 3) = value(*_functions[i], time, point, elem);
    return result;
  }

  static bool finite(const RankTwoTensor & tensor)
  {
    for (unsigned int i = 0; i < 3; ++i)
      for (unsigned int j = 0; j < 3; ++j)
        if (!std::isfinite(tensor(i, j)))
          return false;
    return true;
  }

private:
  std::vector<const Function *> _functions;
};
