#pragma once
#include "PropertyReadFile.h"
#include "KDTree.h"
#include <unordered_map>

/** Indexed CSV reader with optional verified imported-element-ID bulk lookup. */
class IndexedPropertyReadFile : public PropertyReadFile
{
public:
  static InputParameters validParams();
  IndexedPropertyReadFile(const InputParameters & parameters);
  Real indexedValue(const Point & point, unsigned int column) const;
  void initialSetup() override;
  Real elementValue(const Elem & elem, unsigned int column) const;
  bool hasElementMapping() const
  {
    return !getParam<std::vector<SubdomainName>>("element_blocks").empty();
  }
private:
  std::unique_ptr<KDTree> _index;
  std::unordered_map<dof_id_type, std::size_t> _element_rows;
};
