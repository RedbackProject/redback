#include "CompressionOnlyContactMaterial.h"

#include <algorithm>
#include <cmath>

registerMooseObject("RedbackApp", CompressionOnlyContactMaterial);

InputParameters
CompressionOnlyContactMaterial::validParams()
{
  InputParameters params = ContactMaterial::validParams();
  params.addClassDescription(
      "Memoryless frictionless contact material with compressive normal stress and zero tensile "
      "or tangential stress.");
  params.set<Real>("youngs_modulus_iso") = 0.0;
  params.set<Real>("k_t") = 0.0;
  params.set<MooseEnum>("friction_model") = "none";
  params.addRequiredRangeCheckedParam<Real>(
      "contact_thickness",
      "contact_thickness > 0",
      "Absolute current normal thickness at which mechanical contact activates");
  return params;
}

CompressionOnlyContactMaterial::CompressionOnlyContactMaterial(
    const InputParameters & parameters)
  : ContactMaterial(parameters),
    _contact_thickness_value(getParam<Real>("contact_thickness")),
    _reference_normal_thickness(declareProperty<Real>("reference_normal_thickness")),
    _current_normal_thickness(declareProperty<Real>("current_normal_thickness")),
    _contact_thickness(declareProperty<Real>("contact_thickness")),
    _normalized_contact_thickness(declareProperty<Real>("normalized_contact_thickness")),
    _contact_normal_stretch(declareProperty<Real>("contact_normal_stretch")),
    _contact_closure_output(declareProperty<Real>("contact_closure")),
    _contact_normal_stress(declareProperty<Real>("contact_normal_stress")),
    _contact_active(declareProperty<Real>("contact_active")),
    _contact_topology(declareProperty<Real>("contact_topology"))
{
}

Real
CompressionOnlyContactMaterial::computeEmbeddedThickness(const RankTwoTensor & F) const
{
  if (_current_elem->n_nodes() != _dim + 1)
    mooseError("CompressionOnlyContactMaterial embedded fallback requires TRI3 or TET4 elements.");

  std::vector<Point> x(_current_elem->n_nodes());
  const Point X0 = _current_elem->point(0);
  x[0] = X0;
  for (unsigned int a = 1; a < _current_elem->n_nodes(); ++a)
    x[a] = X0 + F * (_current_elem->point(a) - X0);

  if (_dim == 2)
  {
    const Point e01 = x[1] - x[0];
    const Point e02 = x[2] - x[0];
    const Real twice_area = std::abs(e01(0) * e02(1) - e01(1) * e02(0));
    const Real max_edge =
        std::max({(x[1] - x[0]).norm(), (x[2] - x[1]).norm(), (x[0] - x[2]).norm()});
    if (max_edge <= 0.0 || twice_area <= 0.0)
      mooseException("CompressionOnlyContactMaterial: non-positive current TRI3 thickness.");
    return twice_area / max_edge;
  }

  const Real six_volume =
      std::abs((x[1] - x[0]) * ((x[2] - x[0]).cross(x[3] - x[0])));
  Real max_twice_face_area = 0.0;
  const unsigned int faces[4][3] = {{0, 1, 2}, {0, 1, 3}, {0, 2, 3}, {1, 2, 3}};
  for (const auto & face : faces)
    max_twice_face_area =
        std::max(max_twice_face_area,
                 ((x[face[1]] - x[face[0]]).cross(x[face[2]] - x[face[0]])).norm());
  if (max_twice_face_area <= 0.0 || six_volume <= 0.0)
    mooseException("CompressionOnlyContactMaterial: non-positive current TET4 thickness.");
  return six_volume / max_twice_face_area;
}

Real
CompressionOnlyContactMaterial::computeInterfaceThickness(
    const RankTwoTensor & F, const ContactTopologyInfo & topology) const
{
  const Point N0 = topology.normal;
  const RankTwoTensor C = F.transpose() * F;
  Point CN;
  CN.zero();
  for (unsigned int i = 0; i < _dim; ++i)
    for (unsigned int j = 0; j < _dim; ++j)
      CN(i) += C(i, j) * N0(j);
  const Real lambda_n = std::sqrt(std::max(N0 * CN, 0.0));
  return computeElementHeight(N0) * lambda_n;
}

Real
CompressionOnlyContactMaterial::computePenaltyStiffness(const Real penalty_scale,
                                                         const Real /* h0 */) const
{
  if (_max_penalty_to_bulk_ratio <= 0.0)
    return penalty_scale;
  return std::min(penalty_scale, _max_penalty_to_bulk_ratio * _neighbor_youngs_modulus);
}

RankTwoTensor
CompressionOnlyContactMaterial::computeEmbeddedCauchyStress(const RankTwoTensor & F) const
{
  const Real h_n = computeEmbeddedThickness(F);
  RankTwoTensor sigma;
  sigma.zero();
  const Real closure = std::max(1.0 - h_n / _contact_thickness_value, 0.0);
  if (closure > 0.0)
  {
    RankTwoTensor I;
    I.zero();
    I.addIa(1.0);
    sigma = -computePenaltyStiffness(_k_n, 1.0) * closure * I;
  }
  return sigma;
}

RankTwoTensor
CompressionOnlyContactMaterial::computeCauchyStress(const RankTwoTensor & F) const
{
  if (F.det() <= 0.0)
    mooseException("CompressionOnlyContactMaterial: det(F) <= 0 in a nonlinear trial state.");

  const ContactTopologyInfo topology = classifyTopology();
  if (topology.topology == ContactTopology::Embedded)
    return computeEmbeddedCauchyStress(F);
  if (topology.topology == ContactTopology::Invalid)
    mooseError("CompressionOnlyContactMaterial: invalid contact topology for element ",
               _current_elem->id(), ".");

  const Point N0 = topology.normal;
  const Real h_n = computeInterfaceThickness(F, topology);
  const Real closure = std::max(1.0 - h_n / _contact_thickness_value, 0.0);
  RankTwoTensor sigma;
  sigma.zero();
  if (closure <= 0.0)
    return sigma;

  const Point n = computeCurrentNormal(F, N0);
  const Real pressure = computePenaltyStiffness(_k_n, 1.0) * closure;
  for (unsigned int i = 0; i < _dim; ++i)
    for (unsigned int j = 0; j < _dim; ++j)
      sigma(i, j) = -pressure * n(i) * n(j);
  return sigma;
}

void
CompressionOnlyContactMaterial::computeQpProperties()
{
  ContactMaterial::computeQpProperties();

  const ContactTopologyInfo topology = classifyTopology();
  if (topology.topology == ContactTopology::Embedded)
  {
    RankTwoTensor I;
    I.zero();
    I.addIa(1.0);
    const Real h0 = computeEmbeddedThickness(I);
    const Real h_n = computeEmbeddedThickness(computeDeformationGradient());
    const Real normalized_thickness = h_n / _contact_thickness_value;
    const Real closure = std::max(1.0 - normalized_thickness, 0.0);
    _reference_normal_thickness[_qp] = h0;
    _current_normal_thickness[_qp] = h_n;
    _contact_thickness[_qp] = _contact_thickness_value;
    _normalized_contact_thickness[_qp] = normalized_thickness;
    _contact_normal_stretch[_qp] = h_n / h0;
    _contact_closure_output[_qp] = closure;
    _contact_normal_stress[_qp] =
        closure > 0.0 ? -computePenaltyStiffness(_k_n, 1.0) * closure : 0.0;
    _contact_active[_qp] = closure > 0.0 ? 1.0 : 0.0;
    _contact_topology[_qp] = 0.0;
  }
  else
  {
    const Real h0 = computeElementHeight(topology.normal);
    const Real h_n = computeInterfaceThickness(computeDeformationGradient(), topology);
    const Real normalized_thickness = h_n / _contact_thickness_value;
    const Real closure = std::max(1.0 - normalized_thickness, 0.0);
    _reference_normal_thickness[_qp] = h0;
    _current_normal_thickness[_qp] = h_n;
    _contact_thickness[_qp] = _contact_thickness_value;
    _normalized_contact_thickness[_qp] = normalized_thickness;
    const Real lambda_n = h_n / h0;
    _contact_normal_stretch[_qp] = lambda_n;
    _contact_closure_output[_qp] = closure;
    _contact_normal_stress[_qp] =
        closure > 0.0 ? -computePenaltyStiffness(_k_n, 1.0) * closure : 0.0;
    _contact_active[_qp] = closure > 0.0 ? 1.0 : 0.0;
    _contact_topology[_qp] = 1.0;
  }

  if (_contact_active[_qp] == 0.0)
    _Jacobian_mult[_qp].zero();
}
