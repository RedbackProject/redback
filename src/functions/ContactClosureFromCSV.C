#include "ContactClosureFromCSV.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>

registerMooseObject("RedbackApp", ContactClosureFromCSV);

InputParameters
ContactClosureFromCSV::validParams()
{
  InputParameters params = Function::validParams();
  params.addRequiredParam<FileName>("file", "Headerless x,y,z,closure rows for EVERY new contact element.");
  params.addRangeCheckedParam<Real>("tolerance", 1e-10, "tolerance > 0",
                                    "Absolute centroid matching tolerance.");
  return params;
}

ContactClosureFromCSV::ContactClosureFromCSV(const InputParameters & parameters)
  : Function(parameters), _tolerance(getParam<Real>("tolerance"))
{
  std::ifstream input(getParam<FileName>("file"));
  if (!input)
    paramError("file", "Cannot open contact closure table.");
  std::string line;
  while (std::getline(input, line))
  {
    std::replace(line.begin(), line.end(), ',', ' ');
    std::istringstream row(line);
    Real x, y, z, q;
    std::string extra;
    if (!(row >> x >> y >> z >> q) || (row >> extra) || !std::isfinite(x) ||
        !std::isfinite(y) || !std::isfinite(z) || !std::isfinite(q) || q < 0 || q >= 1)
      paramError("file", "Expected finite x,y,z,closure with 0 <= closure < 1 on every row.");
    _centres.emplace_back(x, y, z);
    _closures.push_back(q);
  }
  if (_centres.empty())
    paramError("file", "Empty contact closure table.");
  _index = std::make_unique<KDTree>(_centres, 16);
  for (const auto & centre : _centres)
  {
    std::vector<std::size_t> nearest;
    _index->neighborSearch(centre, std::min(std::size_t(2), _centres.size()), nearest);
    if (nearest.size() > 1 && (_centres[nearest[1]] - centre).norm() <= 2 * _tolerance)
      paramError("file", "Contact centroids are indistinguishable at the requested tolerance.");
  }
}

Real
ContactClosureFromCSV::value(Real, const Point & p) const
{
  std::vector<std::size_t> nearest;
  _index->neighborSearch(p, 1, nearest);
  if ((_centres[nearest[0]] - p).norm() > _tolerance)
    mooseError("ContactClosureFromCSV: no exact centroid match; refusing contact-state extrapolation.");
  return _closures[nearest[0]];
}
