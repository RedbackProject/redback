#include "TemperedContactMaterial.h"
#include "Function.h"

#include "libmesh/elem.h"
#include "libmesh/remote_elem.h"

#include <algorithm>
#include <cmath>
#include <sstream>

registerMooseObject("RedbackApp", TemperedContactMaterial);

InputParameters
TemperedContactMaterial::validParams()
{
  InputParameters params = ContactMaterial::validParams();
  params.addClassDescription("Physical compression-only contact law for use with a separately "
                             "tempered finite-element operator.");

  // The tempered law has exactly zero stress in tension. This inherited
  // regularization parameter is intentionally unused, but a zero default makes
  // generated input files describe that behavior explicitly.
  params.set<Real>("youngs_modulus_iso") = 0.0;
  params.set<Real>("k_t") = 0.0;
  params.addParam<FunctionName>("initial_contact_closure", "0",
      "Element-centroid initial closure in [0,1). Frictionless reference-state initialization.");
  return params;
}

TemperedContactMaterial::TemperedContactMaterial(const InputParameters & parameters)
  : ContactMaterial(parameters),
    _initial_contact_closure(getFunction("initial_contact_closure")),
    _displacement_variables(declareProperty<RealVectorValue>("contact_displacement_variables")),
    _contact_topology_id(declareProperty<Real>("contact_topology_id")),
    _contact_bulk_face_count(declareProperty<Real>("contact_bulk_face_count")),
    _contact_face_count(declareProperty<Real>("contact_face_count")),
    _contact_reference_normal(declareProperty<RealVectorValue>("contact_reference_normal")),
    _incremental_deformation_jacobian(declareProperty<Real>("incremental_deformation_jacobian")),
    _current_element_jacobian(declareProperty<Real>("current_element_jacobian"))
{
  if (_dim == 3 && !isCoupled("disp_z"))
    paramError("disp_z", "is required in 3D.");
  if (getParam<bool>("use_displaced_mesh"))
    paramError("use_displaced_mesh", "Contact F = I + Grad_X(u) requires reference geometry.");
}

Real
TemperedContactMaterial::initialClosure() const
{
  // Always evaluate at the reference centroid and time zero: this is a fixed
  // constitutive reference state, not a time-dependent load or a QP interpolant.
  const Real q = _initial_contact_closure.value(0.0, _current_elem->vertex_average());
  if (!std::isfinite(q) || q < 0.0 || q >= 1.0)
    mooseError("initial_contact_closure must be finite and in [0,1).");
  if (q != 0.0 && _friction_model != "none")
    mooseError("Contact-state initialization currently requires friction_model=none; "
               "tangential and rate-state transfer is not implemented.");
  return q;
}

bool
TemperedContactMaterial::usesDirectionalResponse(const TemperedContactTopology topology) const
{
  return topology == TemperedContactTopology::SingleInterface ||
         topology == TemperedContactTopology::Corner;
}

Real
TemperedContactMaterial::topologyId(const TemperedContactTopology topology) const
{
  switch (topology)
  {
    case TemperedContactTopology::Floating:
      return 0.0;
    case TemperedContactTopology::SingleInterface:
      return 1.0;
    case TemperedContactTopology::Corner:
      return 2.0;
    case TemperedContactTopology::FullyEmbedded:
      return 3.0;
  }
  mooseError("TemperedContactMaterial: unrecognized contact topology.");
}

TemperedContactMaterial::TemperedContactTopologyInfo
TemperedContactMaterial::classifyTemperedTopology() const
{
  const Elem & elem = *_current_elem;
  const unsigned int n_faces = elem.n_sides();
  if ((_dim != 2 && _dim != 3) || n_faces == 0)
    mooseError("TemperedContactMaterial: unsupported or empty contact element ",
               elem.id(), "; dimension=", _dim, ", N_f=", n_faces, ".");
  unsigned int n_bulk_faces = 0;
  Point weighted_normal;
  weighted_normal.zero();
  std::ostringstream candidates;

  for (unsigned int s = 0; s < n_faces; ++s)
  {
    const Elem * neighbor = elem.neighbor_ptr(s);
    if (!neighbor)
      continue;
    if (neighbor == libMesh::remote_elem)
      mooseError("TemperedContactMaterial: cannot classify element ", elem.id(), ", side ", s,
                 " because its complete-face neighbor is remote and unavailable.");
    // Every block to which this material is restricted is a contact block.
    // This also handles adjacent contact elements split across multiple
    // contact subdomains. For an unrestricted material, preserve the legacy
    // same-subdomain interpretation.
    const auto & contact_blocks = blockIDs();
    const bool contact_neighbor = contact_blocks.empty()
                                      ? neighbor->subdomain_id() == elem.subdomain_id()
                                      : contact_blocks.count(neighbor->subdomain_id());
    if (contact_neighbor)
      continue;

    // neighbor_ptr(s) denotes a neighbor sharing the complete side s. Node-only
    // and, in 3D, edge-only adjacency therefore cannot count as a bulk face.
    std::unique_ptr<const Elem> side(elem.build_side_ptr(s));
    Point unit_normal;
    unit_normal.zero();
    Real face_measure = 0.0;

    if (_dim == 2 && side->n_nodes() == 2)
    {
      const Point tangent = side->point(1) - side->point(0);
      face_measure = tangent.norm();
      if (!std::isfinite(face_measure) || face_measure <= 1e-14)
        mooseError("TemperedContactMaterial: zero-length or non-finite bulk-connected edge on "
                   "element ", elem.id(), ", side ", s, ".");
      unit_normal = Point(-tangent(1), tangent(0), 0.0) / face_measure;
    }
    else if (_dim == 3 && side->n_nodes() == 3)
    {
      const Point area_vector =
          (side->point(1) - side->point(0)).cross(side->point(2) - side->point(0));
      const Real twice_area = area_vector.norm();
      if (!std::isfinite(twice_area) || twice_area <= 1e-14)
        mooseError("TemperedContactMaterial: zero-area or non-finite bulk-connected triangular "
                   "face on element ", elem.id(), ", side ", s, ".");
      face_measure = 0.5 * twice_area;
      unit_normal = area_vector / twice_area;
    }
    else
      mooseError("TemperedContactMaterial: unsupported complete bulk-connected face geometry on "
                 "element ", elem.id(), ", side ", s, ". Expected a two-node edge in 2D or a "
                 "three-node triangular face in 3D.");

    // Orient reference normals from the neighboring bulk element toward the
    // contact element; this removes dependence on local side/node ordering.
    const Point bulk_to_contact = elem.vertex_average() - neighbor->vertex_average();
    if (unit_normal * bulk_to_contact < 0.0)
      unit_normal *= -1.0;
    if (!std::isfinite(unit_normal.norm()))
      mooseError("TemperedContactMaterial: non-finite oriented face normal on element ",
                 elem.id(), ", side ", s, ".");

    weighted_normal += face_measure * unit_normal;
    candidates << " side " << s << ":(" << unit_normal(0) << "," << unit_normal(1) << ","
               << unit_normal(2) << ")*" << face_measure;
    ++n_bulk_faces;
  }

  Point zero;
  zero.zero();
  if (n_bulk_faces == 0)
    return {TemperedContactTopology::Floating, zero, n_bulk_faces, n_faces};
  if (n_bulk_faces == n_faces)
    return {TemperedContactTopology::FullyEmbedded, zero, n_bulk_faces, n_faces};

  const Real norm = weighted_normal.norm();
  const auto topology = n_bulk_faces == 1 ? TemperedContactTopology::SingleInterface
                                          : TemperedContactTopology::Corner;
  if (!std::isfinite(norm) || norm <= 1e-12)
    mooseError("TemperedContactMaterial: degenerate ",
               topology == TemperedContactTopology::SingleInterface ? "SINGLE_INTERFACE"
                                                                     : "CORNER",
               " normal for element ", elem.id(), "; N_b=", n_bulk_faces, ", N_f=", n_faces,
               ", weighted sum=(", weighted_normal(0), ",", weighted_normal(1), ",",
               weighted_normal(2), "). Candidate normals:", candidates.str());

  return {topology, weighted_normal / norm, n_bulk_faces, n_faces};
}

Real
TemperedContactMaterial::computePenaltyStiffness(const Real penalty_scale,
                                                 const Real /* h0 */) const
{
  // k_n and k_t are material stress scales. The ordinary finite-element
  // gradients provide the geometric 1/h response; TFEM bounds that response
  // below when the element becomes excessively thin.
  if (_max_penalty_to_bulk_ratio <= 0.0)
    return penalty_scale;

  return std::min(penalty_scale, _max_penalty_to_bulk_ratio * _neighbor_youngs_modulus);
}

Real
TemperedContactMaterial::computeCurrentPenaltyStiffness(const Real penalty_scale,
                                                        const Real h0,
                                                        const Real /* relative_height */) const
{
  return computePenaltyStiffness(penalty_scale, h0);
}

Point
TemperedContactMaterial::computeReferenceTangentialStrainVector(const RankTwoTensor & C,
                                                                const Point & N0) const
{
  RankTwoTensor I;
  I.zero();
  I.addIa(1.0);

  const RankTwoTensor E = 0.5 * (C - I);
  Point EN;
  EN.zero();

  for (unsigned int i = 0; i < _dim; ++i)
    for (unsigned int j = 0; j < _dim; ++j)
      EN(i) += E(i, j) * N0(j);

  const Real normal_part = EN * N0;
  Point gamma;
  gamma.zero();
  for (unsigned int i = 0; i < _dim; ++i)
    gamma(i) = 2.0 * (EN(i) - normal_part * N0(i));

  return gamma;
}

RankTwoTensor
TemperedContactMaterial::computeCauchyStress(const RankTwoTensor & F) const
{
  const RankTwoTensor C = F.transpose() * F;
  const Real J_F = F.det();

  if (!std::isfinite(J_F) || J_F <= 0.0)
    mooseException("TemperedContactMaterial: det(F) <= 0 in a nonlinear trial state. "
                   "Rejecting the nonlinear trial; solver recovery depends on executioner settings.");

  const TemperedContactTopologyInfo topology = classifyTemperedTopology();
  if (!usesDirectionalResponse(topology.topology))
  {
    RankTwoTensor sigma;
    sigma.zero();
    const Real closure = std::max(initialClosure() + (1.0 - initialClosure()) * (1.0 - J_F), 0.0);
    if (closure > 0.0)
    {
      RankTwoTensor I;
      I.zero();
      I.addIa(1.0);
      const Real relative_height =
          std::pow(std::max(J_F, 1e-16), 1.0 / _dim);
      sigma = -computeCurrentPenaltyStiffness(
                   _k_n, _current_elem->hmin(), relative_height) * closure * I;
    }
    return sigma;
  }
  const Point N0 = topology.normal;
  Point CN;
  CN.zero();
  for (unsigned int i = 0; i < _dim; ++i)
    for (unsigned int j = 0; j < _dim; ++j)
      CN(i) += C(i, j) * N0(j);

  const Real J4 = std::max(N0 * CN, 1e-16);
  const Real lambda_n = std::sqrt(J4);

  const Real h0 = computeElementHeight(N0);
  const Real normal_modulus = computeCurrentPenaltyStiffness(_k_n, h0, lambda_n);
  const Real closure_measure = std::max(initialClosure() + (1.0 - initialClosure()) * (1.0 - lambda_n), 0.0);
  const Point n = computeCurrentNormal(F, N0);
  RankTwoTensor sigma;
  sigma.zero();
  for (unsigned int i = 0; i < _dim; ++i)
    for (unsigned int j = 0; j < _dim; ++j)
      sigma(i, j) = -normal_modulus * closure_measure * n(i) * n(j);

  // A complete tangential-plane law: in 3D this treats both tangential
  // directions instead of selecting one arbitrary tangent vector.
  if (_friction_model != "none" && lambda_n < 1.0)
  {
    const Point gamma = computeReferenceTangentialStrainVector(C, N0);
    const Real gamma_magnitude = gamma.norm();

    if (gamma_magnitude > 1e-16)
    {
      const Point S0 = gamma / gamma_magnitude;
      const Point s = computeCurrentTangent(F, S0);
      const Real tau_trial =
          computeCurrentPenaltyStiffness(_k_t, h0, lambda_n) * gamma_magnitude;
      Real tau = tau_trial;

      if (_friction_model != "elastic")
      {
        const Real gamma_rate = computeTangentialStrainRate(gamma_magnitude);
        const Real slip_velocity = computeTangentialSlipVelocity(gamma_rate, h0);
        const Real mu_eff =
            std::max(computeFrictionCoefficient(
                         slip_velocity, _contact_state_variable_old[_qp]),
                     0.0);
        const Point traction = sigma * n;
        const Real sigma_n = std::max(-(traction * n), 0.0);
        tau = std::min(tau_trial, mu_eff * sigma_n);
      }

      RankTwoTensor shear_direction;
      shear_direction.zero();
      for (unsigned int i = 0; i < _dim; ++i)
        for (unsigned int j = 0; j < _dim; ++j)
          shear_direction(i, j) = s(i) * n(j) + n(i) * s(j);

      sigma += tau * shear_direction;
    }
  }

  return sigma;
}

void
TemperedContactMaterial::computeQpProperties()
{
  const RankTwoTensor F = computeDeformationGradient();
  const Real J_F = F.det();
  if (!std::isfinite(J_F) || J_F <= 0.0)
    mooseException("TemperedContactMaterial: nonpositive or non-finite det(F) in trial state.");
  _displacement_variables[_qp] = RealVectorValue(
      coupled("disp_x"), coupled("disp_y"), isCoupled("disp_z") ? coupled("disp_z") : -1.0);
  // Current measure is also used by evolving TFEM geometry.
  const Real J_elem_ref = (_dim == 2 ? 2.0 : 6.0) * _current_elem->volume();
  _incremental_deformation_jacobian[_qp] = J_F;
  _current_element_jacobian[_qp] = J_elem_ref * J_F;
  const RankTwoTensor C = F.transpose() * F;
  RankTwoTensor I;
  I.zero();
  I.addIa(1.0);
  _strain[_qp] = 0.5 * (C - I);

  const TemperedContactTopologyInfo topology = classifyTemperedTopology();
  const bool directional = usesDirectionalResponse(topology.topology);

  _contact_topology_id[_qp] = topologyId(topology.topology);
  _contact_bulk_face_count[_qp] = topology.n_bulk_faces;
  _contact_face_count[_qp] = topology.n_faces;
  _contact_reference_normal[_qp] = topology.normal;

  const Real penalty_height =
      directional ? computeElementHeight(topology.normal) : _current_elem->hmin();
  Real relative_height = std::pow(std::max(J_F, 1e-16), 1.0 / _dim);
  if (directional)
  {
    Point CN;
    CN.zero();
    for (unsigned int i = 0; i < _dim; ++i)
      for (unsigned int j = 0; j < _dim; ++j)
        CN(i) += C(i, j) * topology.normal(j);
    relative_height = std::sqrt(std::max(topology.normal * CN, 1e-16));
  }
  _contact_normal_penalty_stiffness[_qp] =
      computeCurrentPenaltyStiffness(_k_n, penalty_height, relative_height);
  _contact_tangential_penalty_stiffness[_qp] =
      directional ? computeCurrentPenaltyStiffness(_k_t, penalty_height, relative_height) : 0.0;
  _contact_tangential_strain[_qp] = 0.0;
  _contact_tangential_strain_rate[_qp] = 0.0;
  _contact_tangential_slip_rate[_qp] = 0.0;
  _contact_tangential_stress[_qp] = 0.0;
  _contact_friction_coefficient[_qp] = 0.0;
  _contact_sliding[_qp] = 0.0;
  _contact_state_variable[_qp] = _contact_state_variable_old[_qp];
  _contact_cumulative_slip[_qp] = _contact_cumulative_slip_old[_qp];
  _biot_coefficient[_qp] = 0.0;
  _mixture_gravity_term[_qp] = RealVectorValue(0.0, 0.0, 0.0);

  if (!directional)
  {
    _J4[_qp] = 0.0;
    _lambda_n[_qp] = relative_height;
    _h_current[_qp] = penalty_height * relative_height;
    _closure[_qp] = std::max(initialClosure() + (1.0 - initialClosure()) * (1.0 - J_F), 0.0);
    _closure_gap[_qp] = penalty_height *
        std::max(std::pow(1.0 - initialClosure(), -1.0 / _dim) - relative_height, 0.0);
    _h0[_qp] = _current_elem->hmin();
    _h0_current[_qp] = _h0[_qp];
  }
  else
  {
    const Point N0 = topology.normal;
    Point CN;
    CN.zero();
    for (unsigned int i = 0; i < _dim; ++i)
      for (unsigned int j = 0; j < _dim; ++j)
        CN(i) += C(i, j) * N0(j);
    const Real J4 = std::max(N0 * CN, 1e-16);
    const Real lambda_n = std::sqrt(J4);
    const Real h0 = computeElementHeight(N0);
    const Point gamma = computeReferenceTangentialStrainVector(C, N0);
    const Real gamma_magnitude = gamma.norm();
    const Real gamma_rate = computeTangentialStrainRate(gamma_magnitude);
    const Real slip_velocity = computeTangentialSlipVelocity(gamma_rate, h0);

    _J4[_qp] = J4;
    _lambda_n[_qp] = lambda_n;
    _h_current[_qp] = h0 * lambda_n;
    _closure[_qp] = std::max(initialClosure() + (1.0 - initialClosure()) * (1.0 - lambda_n), 0.0);
    _closure_gap[_qp] = h0 * _closure[_qp] / (1.0 - initialClosure());
    _h0[_qp] = h0;
    _h0_current[_qp] = h0;
    _contact_tangential_strain[_qp] = gamma_magnitude;
    _contact_tangential_strain_rate[_qp] = gamma_rate;
    _contact_tangential_slip_rate[_qp] = slip_velocity;

    if (_friction_model != "none" && _closure[_qp] > 0.0)
    {
      const Real tau_trial = _contact_tangential_penalty_stiffness[_qp] * gamma_magnitude;
      Real tau = tau_trial;
      if (_friction_model != "elastic")
      {
        const Real mu_eff = std::max(
            computeFrictionCoefficient(slip_velocity, _contact_state_variable_old[_qp]), 0.0);
        const Point n = computeCurrentNormal(F, N0);
        const RankTwoTensor stress = computeCauchyStress(F);
        const Real sigma_n = std::max(-((stress * n) * n), 0.0);
        const Real tau_limit = mu_eff * sigma_n;
        _contact_friction_coefficient[_qp] = mu_eff;
        if (tau_trial > tau_limit)
        {
          tau = tau_limit;
          _contact_sliding[_qp] = 1.0;
        }
      }
      _contact_tangential_stress[_qp] = tau;
      if (_friction_model == "rate-and-state" && _dt > 0.0)
      {
        _contact_state_variable[_qp] =
            computeUpdatedRateStateVariable(_contact_state_variable_old[_qp], slip_velocity);
        _contact_cumulative_slip[_qp] =
            _contact_cumulative_slip_old[_qp] + slip_velocity * _dt;
      }
    }
  }

  _stress[_qp] = computeCauchyStress(F);
  _Jacobian_mult[_qp] = computeNumericalTangent(F);
  Real tangent_norm_squared = 0.0;
  for (unsigned int i = 0; i < _dim; ++i)
    for (unsigned int j = 0; j < _dim; ++j)
      for (unsigned int k = 0; k < _dim; ++k)
        for (unsigned int l = 0; l < _dim; ++l)
          tangent_norm_squared +=
              _Jacobian_mult[_qp](i, j, k, l) * _Jacobian_mult[_qp](i, j, k, l);
  _contact_constitutive_tangent_norm[_qp] = std::sqrt(tangent_norm_squared);
}

Real
TemperedContactMaterial::currentPenaltyDerivative(Real, Real, Real) const
{
  return 0.0;
}

RankFourTensor
TemperedContactMaterial::computeNumericalTangent(const RankTwoTensor & F) const
{
  if (_friction_model != "none")
    return ContactMaterial::computeNumericalTangent(F);
  // Exact d sigma / d F avoids cancellation and unilateral-branch crossing
  // when a reference reset imports closures near machine precision.
  const Real J = F.det();
  if (!std::isfinite(J) || J <= 0.0)
    mooseException("TemperedContactMaterial: invalid det(F) in frictionless tangent.");
  const auto inverse = F.inverse();
  const auto topology = classifyTemperedTopology();
  const bool directional = usesDirectionalResponse(topology.topology);
  const Real q0 = initialClosure();
  Point FN, n;
  FN.zero();
  n.zero();
  Real stretch = J;
  if (directional)
  {
    for (unsigned i = 0; i < _dim; ++i)
      for (unsigned j = 0; j < _dim; ++j)
        FN(i) += F(i,j) * topology.normal(j);
    stretch = std::sqrt(std::max(FN * FN, 1e-16));
    n = computeCurrentNormal(F, topology.normal);
  }
  const Real relative = directional ? stretch : std::pow(J, 1.0 / _dim);
  const Real h0 = directional ? computeElementHeight(topology.normal) : _current_elem->hmin();
  const Real modulus = computeCurrentPenaltyStiffness(_k_n, h0, relative);
  const Real dmodulus = currentPenaltyDerivative(_k_n, h0, relative);
  const Real raw_closure = q0 + (1.0-q0)*(1.0-stretch);
  const Real closure = std::max(raw_closure, 0.0);
  const Real active = raw_closure > 0.0 ? 1.0 : (raw_closure < 0.0 ? 0.0 : 0.5);
  RankFourTensor tangent;
  tangent.zero();
  for (unsigned k = 0; k < _dim; ++k)
    for (unsigned l = 0; l < _dim; ++l)
    {
      const Real dstretch = directional ? FN(k)*topology.normal(l)/stretch : J*inverse(l,k);
      const Real drelative = directional ? dstretch : relative*inverse(l,k)/_dim;
      const Real pressure = modulus*closure;
      const Real dpressure = dmodulus*drelative*closure-modulus*active*(1.0-q0)*dstretch;
      Real projection = 0.0;
      if (directional)
        for (unsigned a = 0; a < _dim; ++a)
          projection += n(a)*inverse(l,a);
      for (unsigned i = 0; i < _dim; ++i)
        for (unsigned j = 0; j < _dim; ++j)
          if (directional)
          {
            const Real dni = -n(k)*(inverse(l,i)-n(i)*projection);
            const Real dnj = -n(k)*(inverse(l,j)-n(j)*projection);
            tangent(i,j,k,l) = -dpressure*n(i)*n(j)-pressure*(dni*n(j)+n(i)*dnj);
          }
          else
            tangent(i,j,k,l) = i == j ? -dpressure : 0.0;
    }
  return tangent;
}
