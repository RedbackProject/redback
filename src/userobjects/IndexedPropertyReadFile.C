#include "IndexedPropertyReadFile.h"
#include <algorithm>
#include <limits>
#include "MooseMesh.h"
#include "libmesh/elem.h"
#include <fstream>
#include <iomanip>
#include <cmath>

registerMooseObject("RedbackApp", IndexedPropertyReadFile);

InputParameters
IndexedPropertyReadFile::validParams()
{
  auto params = PropertyReadFile::validParams();
  params.addParam<std::vector<SubdomainName>>("element_blocks", {},
      "Bulk blocks requiring exact centroid verification and cached imported-element-ID lookup.");
  params.addParam<Real>("element_match_tolerance", 1e-9, "Maximum exact centroid matching distance.");
  params.addParam<FileName>("element_map_file", "", "Optional per-rank imported ID mapping audit prefix.");
  return params;
}

IndexedPropertyReadFile::IndexedPropertyReadFile(const InputParameters & parameters)
  : PropertyReadFile(parameters)
{
  if (_read_type != ReadTypeEnum::VORONOI || _rve_type != "none" ||
      _use_random_tesselation || _prop_file_names.size() != 1 ||
      !getParam<bool>("load_first_file_on_construction"))
    mooseError("IndexedPropertyReadFile requires a single, constructor-loaded, nonperiodic "
               "Voronoi CSV with explicit centres.");
  _index = std::make_unique<KDTree>(_center, 16);
  for (std::size_t row = 0; row < _center.size(); ++row)
    for (const auto value : _reader.getData(row))
      if (!std::isfinite(value))
        mooseError("IndexedPropertyReadFile: nonfinite required history.");
}

void
IndexedPropertyReadFile::initialSetup()
{
  const auto & blocks = getParam<std::vector<SubdomainName>>("element_blocks");
  if (blocks.empty())
    return;
  std::set<SubdomainID> ids;
  for (const auto & name : blocks)
    ids.insert(_mesh.getSubdomainID(name));
  const Real tol = getParam<Real>("element_match_tolerance");
  std::ofstream audit;
  if (!getParam<FileName>("element_map_file").empty())
  {
    audit.open(getParam<FileName>("element_map_file") + ".rank" + std::to_string(processor_id()) + ".csv");
    if (!audit)
      mooseError("Cannot write imported bulk element ID audit.");
    audit << "imported_element_id,csv_row,gmsh_element_id,centroid_error\n" << std::setprecision(17);
  }
  _element_rows.clear();
  for (const auto * elem : _mesh.getMesh().active_element_ptr_range())
    if (ids.count(elem->subdomain_id()))
    {
      std::vector<std::size_t> nearest;
      const Point centre = elem->vertex_average();
      _index->neighborSearch(centre, std::min(std::size_t(2), _center.size()), nearest);
      if (nearest.empty() || (_center[nearest[0]] - centre).norm() > tol ||
          (nearest.size() > 1 && (_center[nearest[1]] - centre).norm() <= tol))
        mooseError("Bulk history: imported element ", elem->id(),
                   " has no unique exact verified centroid; refusing nearest-element extrapolation.");
      _element_rows.emplace(elem->id(), nearest[0]);
      if (audit)
        audit << elem->id() << ',' << nearest[0] << ','
              << (getNumProperties() > 31 ? _reader.getData(nearest[0])[31] : -1) << ','
              << (_center[nearest[0]] - centre).norm() << '\n';
    }
}

Real
IndexedPropertyReadFile::elementValue(const Elem & elem, unsigned int column) const
{
  if (getParam<std::vector<SubdomainName>>("element_blocks").empty())
    return indexedValue(elem.vertex_average(), column);
  const auto row = _element_rows.find(elem.id());
  if (row == _element_rows.end() || column >= getNumProperties())
    mooseError("Bulk history: missing verified imported element ID or required column.");
  return _reader.getData(row->second)[column];
}

Real
IndexedPropertyReadFile::indexedValue(const Point & point, unsigned int column) const
{
  if (column >= getNumProperties())
    mooseError("IndexedPropertyReadFile: column out of range.");
  std::vector<std::size_t> nearest;
  _index->neighborSearch(point, 1, nearest);
  std::size_t row = nearest.front();
  Real distance = (_center[row] - point).norm();
  // Include equal-distance candidates and recompute the original Euclidean
  // norm. The original linear scan picks the lowest CSV row on an exact tie.
  std::vector<nanoflann::ResultItem<std::size_t, Real>> candidates;
  _index->radiusSearch(point, distance + 1e-12 * std::max(1.0, distance), candidates);
  for (const auto & candidate : candidates)
  {
    const Real candidate_distance = (_center[candidate.first] - point).norm();
    if (candidate_distance < distance || (candidate_distance == distance && candidate.first < row))
    {
      row = candidate.first;
      distance = candidate_distance;
    }
  }
  return _reader.getData(row)[column];
}
