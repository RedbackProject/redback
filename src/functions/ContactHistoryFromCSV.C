#include "ContactHistoryFromCSV.h"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>

registerMooseObject("RedbackApp", ContactHistoryFromCSV);

InputParameters
ContactHistoryFromCSV::validParams()
{
  InputParameters params = Function::validParams();
  params.addRequiredParam<FileName>("file",
                                    "Headerless x,y,z,state,cumulative_slip rows.");
  MooseEnum field("state cumulative_slip", "state");
  params.addParam<MooseEnum>("field", field, "History field to return.");
  params.addRangeCheckedParam<Real>("tolerance", 1e-10, "tolerance > 0",
                                    "Absolute centroid matching tolerance.");
  return params;
}

ContactHistoryFromCSV::ContactHistoryFromCSV(const InputParameters & parameters)
  : Function(parameters),
    _field(getParam<MooseEnum>("field")),
    _tolerance(getParam<Real>("tolerance"))
{
  std::ifstream input(getParam<FileName>("file"));
  if (!input)
    paramError("file", "Cannot open contact history table.");
  std::string line;
  while (std::getline(input, line))
  {
    std::replace(line.begin(), line.end(), ',', ' ');
    std::istringstream row(line);
    Real x, y, z, state, cumulative_slip;
    std::string extra;
    if (!(row >> x >> y >> z >> state >> cumulative_slip) || (row >> extra) ||
        !std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z) ||
        !std::isfinite(state) || state <= 0.0 || !std::isfinite(cumulative_slip) ||
        cumulative_slip < 0.0)
      paramError("file", "Expected finite x,y,z,state,cumulative_slip rows with "
                         "state > 0 and cumulative_slip >= 0.");
    _centres.emplace_back(x, y, z);
    _values.push_back(_field == "state" ? state : cumulative_slip);
  }
  if (_centres.empty())
    paramError("file", "Empty contact history table.");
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
ContactHistoryFromCSV::value(Real, const Point & p) const
{
  std::vector<std::size_t> nearest;
  _index->neighborSearch(p, 1, nearest);
  if ((_centres[nearest[0]] - p).norm() > _tolerance)
    mooseError("ContactHistoryFromCSV: no exact centroid match; refusing contact-state "
               "extrapolation.");
  return _values[nearest[0]];
}
