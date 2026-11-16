#include "ContactMaterial.h"

#include "Function.h"
#include "libmesh/elem.h"

#include <cmath>
#include <limits>
registerMooseObject("RedbackApp", ContactMaterial);

InputParameters
ContactMaterial::validParams()
{
  InputParameters params = Material::validParams();

  params.addRequiredCoupledVar("disp_x", "The x displacement");
  params.addRequiredCoupledVar("disp_y", "The y displacement");
  params.addCoupledVar("disp_z", 0.0, "The z displacement");

  params.addParam<Real>(
      "youngs_modulus_iso", 1e-9, "Small isotropic Young's modulus for regularization");
  params.addParam<Real>(
      "poisson_ratio_iso", 0.0, "Small isotropic Poisson ratio for regularization");

  params.addRequiredParam<Real>("k_n", "Contact stiffness scale");
  params.addParam<Real>("k_t", "Tangential contact stiffness scale. Defaults to k_n.");
  params.addParam<Real>("contact_exponent", 2.0, "Contact stiffening exponent");
  params.addParam<Real>(
      "neighbor_youngs_modulus",
      0.0,
      "Representative Young's modulus of the bulk elements next to the contact element");
  params.addParam<Real>(
      "max_penalty_to_bulk_ratio",
      0.0,
      "Optional cap on the base penalty stiffness k/h0 relative to "
      "neighbor_youngs_modulus. A value of zero disables the cap.");

  MooseEnum h0_method("normal_extent y_extent hmin equivalent_radius", "normal_extent");
  params.addParam<MooseEnum>("h0_method", h0_method, "Method to compute reference element height");
  params.addParam<std::vector<SubdomainName>>(
      "normal_neighbor_subdomains",
      {},
      "Deprecated compatibility parameter. Topology is now classified from direct faces: every "
      "different-subdomain neighbor is a solid neighbor.");

  MooseEnum contact_measure("J4 lambda", "J4");
  params.addParam<MooseEnum>(
      "contact_measure", contact_measure, "Compression measure used in anisotropic contact law");

  MooseEnum friction_model(
      "none elastic rate-independent rate-dependent rate-and-state", "none");
  params.addParam<MooseEnum>("friction_model", friction_model, "Tangential/friction model");

  params.addParam<Real>("friction_coefficient", 0.0, "Constant Coulomb friction coefficient");
  params.addParam<Real>("friction_coefficient_static",
                        "Static friction coefficient for rate-dependent friction");
  params.addParam<Real>("friction_coefficient_dynamic",
                        "Dynamic friction coefficient for rate-dependent friction");
  params.addParam<Real>("friction_reference_velocity",
                        "Reference physical tangential slip velocity for rate-dependent friction");
  params.addParam<Real>("friction_reference_strain_rate",
                        1e-12,
                        "Deprecated alias for friction_reference_velocity.");
  MooseEnum rate_state_evolution("aging slip", "aging");
  params.addParam<MooseEnum>("rate_state_evolution",
                             rate_state_evolution,
                             "Rate-and-state state evolution law: aging or slip.");
  params.addParam<Real>("rate_state_a", 0.0, "Direct-effect coefficient for rate-and-state friction");
  params.addParam<Real>("rate_state_b", 0.0, "Evolution-effect coefficient for rate-and-state friction");
  params.addParam<Real>("rate_state_dc",
                        1.0,
                        "Critical slip distance for rate-and-state friction");
  params.addParam<Real>("rate_state_state_initial",
                        "Initial state variable for rate-and-state friction. Defaults to "
                        "rate_state_dc / friction_reference_velocity.");
  params.addParam<Real>("cumulative_slip_initial",
                        0.0,
                        "Initial cumulative physical slip for rate-and-state friction.");
  params.addParam<FunctionName>("initial_rate_state_variable",
                                "Function defining the initial rate-and-state variable.");
  params.addParam<FunctionName>("initial_cumulative_slip",
                                "Function defining cumulative slip at initialization.");

  params.addParam<Real>(
      "tangent_perturbation", 1e-8, "Perturbation size for numerical tangent calculation");

  return params;
}

ContactMaterial::ContactMaterial(const InputParameters & parameters)
  : Material(parameters),
    _grad_disp_x(coupledGradient("disp_x")),
    _grad_disp_y(coupledGradient("disp_y")),
    _grad_disp_z(coupledGradient("disp_z")),
    _dim(_mesh.dimension()),
    _youngs_modulus_iso(getParam<Real>("youngs_modulus_iso")),
    _poisson_ratio_iso(getParam<Real>("poisson_ratio_iso")),
    _k_n(getParam<Real>("k_n")),
    _k_t(isParamValid("k_t") ? getParam<Real>("k_t") : _k_n),
    _contact_exponent(getParam<Real>("contact_exponent")),
    _neighbor_youngs_modulus(getParam<Real>("neighbor_youngs_modulus")),
    _max_penalty_to_bulk_ratio(getParam<Real>("max_penalty_to_bulk_ratio")),
    _h0_method(getParam<MooseEnum>("h0_method")),
    _contact_measure(getParam<MooseEnum>("contact_measure")),
    _friction_model(getParam<MooseEnum>("friction_model")),
    _rate_state_evolution(getParam<MooseEnum>("rate_state_evolution")),
    _friction_coefficient(getParam<Real>("friction_coefficient")),
    _friction_coefficient_static(isParamValid("friction_coefficient_static")
                                     ? getParam<Real>("friction_coefficient_static")
                                     : _friction_coefficient),
    _friction_coefficient_dynamic(isParamValid("friction_coefficient_dynamic")
                                      ? getParam<Real>("friction_coefficient_dynamic")
                                      : _friction_coefficient),
    _friction_reference_velocity(isParamValid("friction_reference_velocity")
                                     ? getParam<Real>("friction_reference_velocity")
                                     : getParam<Real>("friction_reference_strain_rate")),
    _rate_state_a(getParam<Real>("rate_state_a")),
    _rate_state_b(getParam<Real>("rate_state_b")),
    _rate_state_dc(getParam<Real>("rate_state_dc")),
    _rate_state_state_initial(
        isParamValid("rate_state_state_initial")
            ? getParam<Real>("rate_state_state_initial")
            : getParam<Real>("rate_state_dc") /
                  std::max(isParamValid("friction_reference_velocity")
                               ? getParam<Real>("friction_reference_velocity")
                               : getParam<Real>("friction_reference_strain_rate"),
                           1e-16)),
    _cumulative_slip_initial(getParam<Real>("cumulative_slip_initial")),
    _initial_rate_state_variable(isParamValid("initial_rate_state_variable")
                                     ? &getFunction("initial_rate_state_variable")
                                     : nullptr),
    _initial_cumulative_slip(isParamValid("initial_cumulative_slip")
                                 ? &getFunction("initial_cumulative_slip")
                                 : nullptr),
    _tangent_perturbation(getParam<Real>("tangent_perturbation")),
    _stress(declareProperty<RankTwoTensor>("stress")),
    _Jacobian_mult(declareProperty<RankFourTensor>("Jacobian_mult")),
    _strain(declareProperty<RankTwoTensor>("strain")),
    _biot_coefficient(declareProperty<Real>("biot_coefficient")),
    _mixture_gravity_term(declareProperty<RealVectorValue>("mixture_gravity_term")),
    _lambda_n(declareProperty<Real>("lambda_n")),
    _J4(declareProperty<Real>("J4")),
    _closure(declareProperty<Real>("closure")),
    _closure_gap(declareProperty<Real>("closure_gap")),
    _h_current(declareProperty<Real>("h_current")),
    _h0(declareProperty<Real>("h0")),
    _h0_current(declareProperty<Real>("h0_current")),
    _contact_normal_penalty_stiffness(
        declareProperty<Real>("contact_normal_penalty_stiffness")),
    _contact_tangential_penalty_stiffness(
        declareProperty<Real>("contact_tangential_penalty_stiffness")),
    _contact_constitutive_tangent_norm(
        declareProperty<Real>("contact_constitutive_tangent_norm")),
    _contact_tangential_strain(declareProperty<Real>("contact_tangential_strain")),
    _contact_tangential_strain_old(getMaterialPropertyOld<Real>("contact_tangential_strain")),
    _contact_tangential_strain_rate(declareProperty<Real>("contact_tangential_strain_rate")),
    _contact_tangential_slip_rate(declareProperty<Real>("contact_tangential_slip_rate")),
    _contact_tangential_stress(declareProperty<Real>("contact_tangential_stress")),
    _contact_friction_coefficient(declareProperty<Real>("contact_friction_coefficient")),
    _contact_sliding(declareProperty<Real>("contact_sliding")),
    _contact_state_variable(declareProperty<Real>("contact_state_variable")),
    _contact_state_variable_old(getMaterialPropertyOld<Real>("contact_state_variable")),
    _contact_cumulative_slip(declareProperty<Real>("contact_cumulative_slip")),
    _contact_cumulative_slip_old(getMaterialPropertyOld<Real>("contact_cumulative_slip"))
{
  if (_k_n < 0.0)
    mooseError("ContactMaterial: k_n must be non-negative.");
  if (_k_t < 0.0)
    mooseError("ContactMaterial: k_t must be non-negative.");
  if (_max_penalty_to_bulk_ratio < 0.0)
    mooseError("ContactMaterial: max_penalty_to_bulk_ratio must be non-negative.");
  if (_max_penalty_to_bulk_ratio > 0.0 && _neighbor_youngs_modulus <= 0.0)
    mooseError("ContactMaterial: neighbor_youngs_modulus must be positive when "
               "max_penalty_to_bulk_ratio is enabled.");
  if (_friction_reference_velocity <= 0.0)
    mooseError("ContactMaterial: friction_reference_velocity must be positive.");
  if (_rate_state_dc <= 0.0)
    mooseError("ContactMaterial: rate_state_dc must be positive.");
  if (!std::isfinite(_cumulative_slip_initial) || _cumulative_slip_initial < 0.0)
    mooseError("ContactMaterial: cumulative_slip_initial must be finite and nonnegative.");
  if ((_initial_rate_state_variable || _initial_cumulative_slip) &&
      _friction_model != "rate-and-state")
    mooseError("ContactMaterial: rate-and-state initialization functions require "
               "friction_model = rate-and-state.");
}

Real
ContactMaterial::computePenaltyStiffness(const Real penalty_scale, const Real h0) const
{
  const Real uncapped = penalty_scale / std::max(h0, 1e-16);

  if (_max_penalty_to_bulk_ratio <= 0.0)
    return uncapped;

  return std::min(uncapped, _max_penalty_to_bulk_ratio * _neighbor_youngs_modulus);
}

void
ContactMaterial::initQpStatefulProperties()
{
  _contact_tangential_strain[_qp] = 0.0;
  _contact_tangential_strain_rate[_qp] = 0.0;
  _contact_tangential_stress[_qp] = 0.0;
  _contact_friction_coefficient[_qp] = 0.0;
  _contact_sliding[_qp] = 0.0;
  const Point centroid = _current_elem->vertex_average();
  _contact_state_variable[_qp] =
      _initial_rate_state_variable
          ? _initial_rate_state_variable->value(_t, centroid)
          : _rate_state_state_initial;
  _contact_cumulative_slip[_qp] =
      _initial_cumulative_slip ? _initial_cumulative_slip->value(_t, centroid)
                               : _cumulative_slip_initial;
  if (!std::isfinite(_contact_state_variable[_qp]) || _contact_state_variable[_qp] <= 0.0)
    mooseError("ContactMaterial: initial rate-and-state variable must be finite and positive.");
  if (!std::isfinite(_contact_cumulative_slip[_qp]) || _contact_cumulative_slip[_qp] < 0.0)
    mooseError("ContactMaterial: initial cumulative slip must be finite and nonnegative.");
}

RankTwoTensor
ContactMaterial::computeDeformationGradient() const
{
  RankTwoTensor grad_u;
  grad_u.zero();

  for (unsigned int j = 0; j < _dim; ++j)
  {
    grad_u(0, j) = _grad_disp_x[_qp](j);
    grad_u(1, j) = _grad_disp_y[_qp](j);

    if (_dim == 3)
      grad_u(2, j) = _grad_disp_z[_qp](j);
  }

  RankTwoTensor F = grad_u;
  F.addIa(1.0);
  return F;
}

ContactMaterial::ContactTopologyInfo
ContactMaterial::classifyTopology() const
{
  const Elem * elem = _current_elem;
  unsigned int n_solid = 0;
  unsigned int n_contact = 0;
  unsigned int n_free = 0;

  for (unsigned int s = 0; s < elem->n_sides(); ++s)
  {
    const Elem * neighbor = elem->neighbor_ptr(s);
    if (!neighbor)
      ++n_free;
    else if (neighbor->subdomain_id() == elem->subdomain_id())
      ++n_contact;
    else
      ++n_solid;
  }

  Point zero;
  zero.zero();

  // Case 2: every face is connected, so there is no free interface boundary.
  if (n_free == 0)
    return {ContactTopology::Embedded, zero};

  // Case 3: floating contact cells have no direct connection to a solid.
  if (n_solid == 0)
    return {ContactTopology::Embedded, zero};

  // Cases 1 and 4 both use the solid faces of this element only. Case 1 has
  // one contribution; case 4 is their directly summed, measure-weighted average.
  Point normal_sum;
  normal_sum.zero();
  bool valid_geometry = _dim == 2 || _dim == 3;

  for (unsigned int s = 0; s < elem->n_sides(); ++s)
  {
    const Elem * neighbor = elem->neighbor_ptr(s);
    if (!neighbor || neighbor->subdomain_id() == elem->subdomain_id())
      continue;

    std::unique_ptr<const Elem> side(elem->build_side_ptr(s));
    Point contribution;
    contribution.zero();

    if (_dim == 2 && side->n_nodes() >= 2)
    {
      Point tangent = side->point(1) - side->point(0);
      const Real length = tangent.norm();
      if (length < 1e-14)
      {
        valid_geometry = false;
        continue;
      }

      tangent /= length;
      Point normal(-tangent(1), tangent(0), 0.0);
      if (normal * (neighbor->vertex_average() - elem->vertex_average()) < 0.0)
        normal *= -1.0;
      contribution = length * normal;
    }
    else if (_dim == 3 && side->n_nodes() >= 3)
    {
      Point normal = (side->point(1) - side->point(0))
                         .cross(side->point(2) - side->point(0));
      const Real norm = normal.norm();
      if (norm < 1e-14)
      {
        valid_geometry = false;
        continue;
      }

      const Real area = 0.5 * norm;
      normal /= norm;
      if (normal * (neighbor->vertex_average() - elem->vertex_average()) < 0.0)
        normal *= -1.0;
      contribution = area * normal;
    }
    else
    {
      valid_geometry = false;
      continue;
    }

    normal_sum += contribution;
  }

  const Real normal_norm = normal_sum.norm();
  const bool complete_face_count =
      n_solid + n_contact + n_free == elem->n_sides();
  if (complete_face_count && valid_geometry && n_solid >= 1 && n_free >= 1 &&
      normal_norm >= 1e-12)
    return {ContactTopology::Interface, normal_sum / normal_norm};

  return {ContactTopology::Invalid, zero};
}

RankTwoTensor
ContactMaterial::computeEmbeddedCauchyStress(const RankTwoTensor & F) const
{
  // add j_min
  const Real J = F.det();
  if (!std::isfinite(J) || J <= 0.0)
    mooseError("ContactMaterial: det(F) <= 0.");

  RankTwoTensor sigma;
  sigma.zero();
  if (J < 1.0)
  {
    RankTwoTensor I;
    I.zero();
    I.addIa(1.0);
    const Real penalty = computePenaltyStiffness(_k_n, _current_elem->hmin());
    sigma = -penalty * std::pow(1.0 - J, _contact_exponent) * I;
  }
  return sigma;
}

Point
ContactMaterial::computeTangent(const Point & N0) const
{
  Point S0;

  if (_dim == 2)
  {
    S0(0) = -N0(1);
    S0(1) =  N0(0);
    S0(2) =  0.0;
  }
  else
  {
    Point a(1.0, 0.0, 0.0);

    if (std::abs(N0 * a) > 0.9)
      a = Point(0.0, 1.0, 0.0);

    S0 = a - (a * N0) * N0;

    const Real norm = S0.norm();

    if (!std::isfinite(norm) || norm < 1e-12)
      mooseError("computeTangent: failed to construct tangent.");

    S0 /= norm;
  }

  return S0;
}

Point
ContactMaterial::computeCurrentNormal(const RankTwoTensor & F,
                                      const Point & N0) const
{
  RankTwoTensor FinvT = F.inverse().transpose();

  Point n;
  n.zero();

  for (unsigned int i = 0; i < _dim; ++i)
    for (unsigned int j = 0; j < _dim; ++j)
      n(i) += FinvT(i, j) * N0(j);

  const Real norm = n.norm();

  if (!std::isfinite(norm) || norm < 1e-12)
    mooseError("computeCurrentNormal: zero norm.");

  return n / norm;
}

Point
ContactMaterial::computeCurrentTangent(const RankTwoTensor & F,
                                       const Point & S0) const
{
  Point s;
  s.zero();

  for (unsigned int i = 0; i < _dim; ++i)
    for (unsigned int j = 0; j < _dim; ++j)
      s(i) += F(i, j) * S0(j);

  const Real norm = s.norm();

  if (!std::isfinite(norm) || norm < 1e-12)
    mooseError("computeCurrentTangent: zero norm.");

  return s / norm;
}

Real
ContactMaterial::computeElementHeight(const Point & N0) const
{
  const Elem * elem = _current_elem;

  if (_h0_method == "hmin")
    return elem->hmin();

  if (_h0_method == "equivalent_radius")
  {
    const Real meas = elem->volume();

    if (_dim == 2)
      return std::sqrt(meas / libMesh::pi);
    else if (_dim == 3)
      return std::cbrt(3.0 * meas / (4.0 * libMesh::pi));
    else
      return meas;
  }

  if (_h0_method == "y_extent")
  {
    Real ymin = std::numeric_limits<Real>::max();
    Real ymax = -std::numeric_limits<Real>::max();

    for (unsigned int i = 0; i < elem->n_nodes(); ++i)
    {
      const Point & p = elem->point(i);
      ymin = std::min(ymin, p(1));
      ymax = std::max(ymax, p(1));
    }

    return std::max(ymax - ymin, 1e-14);
  }

  // Default and recommended: element extent in the reference normal direction
  Real smin = std::numeric_limits<Real>::max();
  Real smax = -std::numeric_limits<Real>::max();

  for (unsigned int i = 0; i < elem->n_nodes(); ++i)
  {
    const Point & p = elem->point(i);
    const Real s = p * N0;

    smin = std::min(smin, s);
    smax = std::max(smax, s);
  }

  return std::max(smax - smin, 1e-14);
}

Real
ContactMaterial::computeReferenceTangentialStrain(const RankTwoTensor & C,
                                                  const Point & N0,
                                                  const Point & S0) const
{
  RankTwoTensor E = C;

  RankTwoTensor I;
  I.zero();
  I.addIa(1.0);

  E -= I;
  E *= 0.5;

  Point EN;
  EN.zero();

  for (unsigned int i = 0; i < _dim; ++i)
    for (unsigned int j = 0; j < _dim; ++j)
      EN(i) += E(i, j) * N0(j);

  return 2.0 * (S0 * EN);
}

Real
ContactMaterial::computeTangentialStrainRate(const Real gamma_t) const
{
  if (_dt <= 0.0)
    return 0.0;

  return (gamma_t - _contact_tangential_strain_old[_qp]) / _dt;
}

Real
ContactMaterial::computeTangentialSlipVelocity(const Real tangential_strain_rate,
                                              const Real h0) const
{
  return std::abs(tangential_strain_rate) * h0;
}

Real
ContactMaterial::computeFrictionCoefficient(const Real slip_velocity,
                                            const Real state_variable) const
{
  if (_friction_model == "rate-independent")
    return _friction_coefficient;

  const Real velocity = std::max(std::abs(slip_velocity), 1e-16);
  const Real velocity_ref = std::max(_friction_reference_velocity, 1e-16);

  if (_friction_model == "rate-dependent")
    return _friction_coefficient_dynamic +
           (_friction_coefficient_static - _friction_coefficient_dynamic) *
               std::exp(-velocity / velocity_ref);

  if (_friction_model == "rate-and-state")
  {
    const Real theta = std::max(state_variable, 1e-16);
    return _friction_coefficient + _rate_state_a * std::log(velocity / velocity_ref) +
           _rate_state_b * std::log(theta * velocity_ref / _rate_state_dc);
  }

  return 0.0;
}

Real
ContactMaterial::computeUpdatedRateStateVariable(const Real state_variable,
                                                 const Real slip_velocity) const
{
  const Real theta_old = std::max(state_variable, 1e-16);
  if (_dt <= 0.0)
    return theta_old;

  Real theta_new = theta_old;
  if (_rate_state_evolution == "aging")
    theta_new = (theta_old + _dt) / (1.0 + _dt * slip_velocity / _rate_state_dc);
  else if (_rate_state_evolution == "slip" && slip_velocity > 0.0)
  {
    const Real x_old = std::max(slip_velocity * theta_old / _rate_state_dc, 1e-300);
    theta_new = (_rate_state_dc / slip_velocity) *
                std::exp(std::exp(-slip_velocity * _dt / _rate_state_dc) * std::log(x_old));
  }

  if (!std::isfinite(theta_new) || theta_new <= 0.0)
    mooseError("ContactMaterial: rate-and-state evolution produced an invalid state "
               "variable in element ",
               _current_elem->id(),
               ".");
  return theta_new;
}

RankTwoTensor
ContactMaterial::computeCauchyStress(const RankTwoTensor & F) const
{
  const RankTwoTensor C = F.transpose() * F;
  const Real J = F.det();

  if (!std::isfinite(J) || J <= 0.0)
    mooseError("ContactMaterial: det(F) <= 0.");

  RankTwoTensor I;
  I.zero();
  I.addIa(1.0);

  const ContactTopologyInfo topology = classifyTopology();
  if (topology.topology == ContactTopology::Embedded)
    return computeEmbeddedCauchyStress(F);
  if (topology.topology == ContactTopology::Invalid)
    mooseError("ContactMaterial: invalid contact topology for element ", _current_elem->id(),
               ". No interface normal was found and the element is neither fully enclosed nor "
               "completely isolated.");
  const Point N0 = topology.normal;

  Point CN;
  CN.zero();

  for (unsigned int i = 0; i < _dim; ++i)
    for (unsigned int j = 0; j < _dim; ++j)
      CN(i) += C(i, j) * N0(j);

  const Real J4_raw = N0 * CN;
  const Real J4 = std::max(J4_raw, 1e-16);
  const Real lambda_n = std::sqrt(J4);

  const Real h0 = computeElementHeight(N0);
  const Real k_n_over_h0 = computePenaltyStiffness(_k_n, h0);

  RankTwoTensor M;
  M.zero();

  for (unsigned int i = 0; i < _dim; ++i)
    for (unsigned int j = 0; j < _dim; ++j)
      M(i, j) = N0(i) * N0(j);

  // ------------------------------------------------------------------
  // Isotropic stabilisation:
  //
  // W_stab = mu/2 * (tr(C) - 3)
  // S_stab = 2 dW/dC = mu I
  // ------------------------------------------------------------------
  const Real mu = _youngs_modulus_iso / (2.0 * (1.0 + _poisson_ratio_iso));
  const RankTwoTensor S_iso = mu * I;

  // ------------------------------------------------------------------
  // Compression-only anisotropic normal contact contribution
  // ------------------------------------------------------------------
  RankTwoTensor S_aniso;
  S_aniso.zero();

  const Real m = _contact_exponent;

  if (_contact_measure == "J4")
  {
    const Real g = std::max(1.0 - J4, 0.0);

    if (g > 0.0)
    {
      const Real term1 = std::pow(g, m) / J4;
      const Real term2 = std::pow(g, m + 1.0) / ((m + 1.0) * J4 * J4);

      const Real factor = -2.0 * k_n_over_h0 * (term1 + term2);

      S_aniso = factor * M;
    }
  }
  else if (_contact_measure == "lambda")
  {
    const Real lambda_reg = std::max(lambda_n, 1e-12);
    const Real g = std::max(1.0 - lambda_reg, 0.0);

    if (g > 0.0)
    {
      const Real term1 = std::pow(g, m) / (lambda_reg * lambda_reg);
      const Real term2 =
          std::pow(g, m + 1.0) / ((m + 1.0) * std::pow(lambda_reg, 3.0));

      const Real factor = -k_n_over_h0 * (term1 + term2);

      S_aniso = factor * M;
    }
  }
  else
    mooseError("Unknown contact_measure.");

  const RankTwoTensor S = S_iso + S_aniso;
  RankTwoTensor sigma = (F * S * F.transpose()) / J;

  // ------------------------------------------------------------------
  // Trial-stick tangential contribution with Coulomb slip projection:
  //
  //   tau_trial = k_t / h0 * gamma_t
  //   |tau| <= mu * sigma_n
  //
  // where gamma_t is the Green-Lagrange engineering shear strain in the
  // reference tangent-normal direction, and sigma_n is positive in
  // compression.
  // ------------------------------------------------------------------
  if (_friction_model != "none" && lambda_n < 1.0)
  {
    const Point S0 = computeTangent(N0);
    const Real gamma_t = computeReferenceTangentialStrain(C, N0, S0);
    const Real gamma_t_rate = computeTangentialStrainRate(gamma_t);
    const Real slip_velocity = computeTangentialSlipVelocity(gamma_t_rate, h0);
    const Real mu_eff = _friction_model == "elastic"
                            ? 0.0
                            : std::max(computeFrictionCoefficient(
                                           slip_velocity, _contact_state_variable_old[_qp]),
                                       0.0);

    const Point n = computeCurrentNormal(F, N0);
    const Point s = computeCurrentTangent(F, S0);

    const Point traction = sigma * n;
    const Real sigma_n = std::max(-(traction * n), 0.0);
    const Real tau_limit = mu_eff * sigma_n;

    const Real tau_trial = computePenaltyStiffness(_k_t, h0) * gamma_t;
    Real tau = tau_trial;

    if (_friction_model != "elastic" && std::abs(tau_trial) > tau_limit)
      tau = (tau_trial >= 0.0 ? 1.0 : -1.0) * tau_limit;

    RankTwoTensor sym_sn;
    sym_sn.zero();

    for (unsigned int i = 0; i < _dim; ++i)
      for (unsigned int j = 0; j < _dim; ++j)
        sym_sn(i, j) = 0.5 * (s(i) * n(j) + n(i) * s(j));

    sigma += tau * sym_sn;
  }

  return sigma;
}

RankFourTensor
ContactMaterial::computeNumericalTangent(const RankTwoTensor & F) const
{
  RankFourTensor Cnum;
  Cnum.zero();

  const Real determinant = F.det();
  if (!std::isfinite(determinant) || determinant <= 0.0)
    mooseException("ContactMaterial: invalid det(F) in nonlinear trial state.");
  if (!std::isfinite(_tangent_perturbation) || _tangent_perturbation <= 0.0)
    mooseException("Contact tangent-evaluation failure: invalid nominal perturbation.");
  const RankTwoTensor inverse = F.inverse();
  for (unsigned int k = 0; k < _dim; ++k)
    for (unsigned int l = 0; l < _dim; ++l)
    {
      // Additive d sigma_ij / d F_kl, with virtual dispatch of the complete law.
      // Bound each rank-one update to a 5% relative determinant change.
      Real eps = _tangent_perturbation * std::max(1.0, std::abs(F(k, l)));
      if (std::abs(inverse(l, k)) > 0.0)
        eps = std::min(eps, 0.05 / std::abs(inverse(l, k)));
      RankTwoTensor previous, derivative;
      bool have_previous = false;
      bool reliable = false;
      for (unsigned int attempt = 0; attempt < 16; ++attempt, eps *= 0.5)
      {
        RankTwoTensor Fp = F, Fm = F;
        Fp(k, l) += eps;
        Fm(k, l) -= eps;
        const Real span = Fp(k, l) - Fm(k, l);
        if (!std::isfinite(eps) || eps <= 0.0 || Fp(k,l) == F(k,l) ||
            Fm(k,l) == F(k,l) || !std::isfinite(span) || span <= 0.0)
          break;
        const Real jp = Fp.det(), jm = Fm.det();
        if (!std::isfinite(jp) || !std::isfinite(jm) || jp <= 0.0 || jm <= 0.0 ||
            std::abs(jp / determinant - 1.0) > 0.1 ||
            std::abs(jm / determinant - 1.0) > 0.1)
          continue;
        derivative = (computeCauchyStress(Fp) - computeCauchyStress(Fm)) / span;
        const Real norm = derivative.L2norm();
        if (!std::isfinite(norm))
          continue;
        // Two resolved positive stencils must agree before accepting a derivative.
        if (have_previous && (derivative - previous).L2norm() <=
            1e-4 * std::max(1.0, norm))
        {
          reliable = true;
          break;
        }
        previous = derivative;
        have_previous = true;
      }
      if (!reliable)
        mooseException("Contact tangent-evaluation failure: no accurate positive resolved stencil "
                       "for F(", k, ",", l, "), det(F)=", determinant, ".");
      for (unsigned int i = 0; i < _dim; ++i)
        for (unsigned int j = 0; j < _dim; ++j)
          Cnum(i, j, k, l) = derivative(i, j);
    }

  return Cnum;
}

void
ContactMaterial::computeQpProperties()
{
  const RankTwoTensor F = computeDeformationGradient();
  const RankTwoTensor C = F.transpose() * F;

  RankTwoTensor I;
  I.zero();
  I.addIa(1.0);

  _strain[_qp] = 0.5 * (C - I);

  const ContactTopologyInfo topology = classifyTopology();
  if (topology.topology == ContactTopology::Invalid)
    mooseError("ContactMaterial: invalid contact topology for element ", _current_elem->id(),
               ". No interface normal was found and the element is neither fully enclosed nor "
               "completely isolated.");

  if (topology.topology == ContactTopology::Embedded)
  {
    const Real J = F.det();
    const Real h0 = _current_elem->hmin();
    _J4[_qp] = 0.0;
    _lambda_n[_qp] = 0.0;
    _h_current[_qp] = 0.0;
    _closure[_qp] = std::max(1.0 - J, 0.0);
    _closure_gap[_qp] = _closure[_qp];
    _h0[_qp] = h0;
    _h0_current[_qp] = h0;
    _contact_normal_penalty_stiffness[_qp] = computePenaltyStiffness(_k_n, h0);
    _contact_tangential_penalty_stiffness[_qp] = 0.0;
    _contact_tangential_strain[_qp] = 0.0;
    _contact_tangential_strain_rate[_qp] = 0.0;
    _contact_tangential_slip_rate[_qp] = 0.0;
    _contact_tangential_stress[_qp] = 0.0;
    _contact_friction_coefficient[_qp] = 0.0;
    _contact_sliding[_qp] = 0.0;
    _contact_state_variable[_qp] = _contact_state_variable_old[_qp];
    _contact_cumulative_slip[_qp] = _contact_cumulative_slip_old[_qp];
    _stress[_qp] = computeEmbeddedCauchyStress(F);
    _Jacobian_mult[_qp] = computeNumericalTangent(F);
    Real tangent_norm_squared = 0.0;
    for (unsigned int i = 0; i < _dim; ++i)
      for (unsigned int j = 0; j < _dim; ++j)
        for (unsigned int k = 0; k < _dim; ++k)
          for (unsigned int l = 0; l < _dim; ++l)
            tangent_norm_squared +=
                _Jacobian_mult[_qp](i, j, k, l) * _Jacobian_mult[_qp](i, j, k, l);
    _contact_constitutive_tangent_norm[_qp] = std::sqrt(tangent_norm_squared);
    _biot_coefficient[_qp] = 0.0;
    _mixture_gravity_term[_qp] = RealVectorValue(0.0, 0.0, 0.0);
    return;
  }

  const Point N0 = topology.normal;

  Point CN;
  CN.zero();

  for (unsigned int i = 0; i < _dim; ++i)
    for (unsigned int j = 0; j < _dim; ++j)
      CN(i) += C(i, j) * N0(j);

  const Real J4_raw = N0 * CN;
  const Real J4 = std::max(J4_raw, 1e-16);
  const Real lambda_n = std::sqrt(J4);

  const Real h0 = computeElementHeight(N0);
  const Real h = h0 * lambda_n;
  const Real closure = h0 - h;
  const Point S0 = computeTangent(N0);
  const Real gamma_t = computeReferenceTangentialStrain(C, N0, S0);
  const Real gamma_t_rate = computeTangentialStrainRate(gamma_t);
  const Real slip_velocity = computeTangentialSlipVelocity(gamma_t_rate, h0);

  _J4[_qp] = J4;
  _lambda_n[_qp] = lambda_n;
  _h_current[_qp] = h;
  _closure[_qp] = closure;
  _closure_gap[_qp] = closure;
  _h0[_qp] = h0;
  _h0_current[_qp] = h0;
  _contact_normal_penalty_stiffness[_qp] = computePenaltyStiffness(_k_n, h0);
  _contact_tangential_penalty_stiffness[_qp] = computePenaltyStiffness(_k_t, h0);
  _contact_tangential_strain[_qp] = gamma_t;
  _contact_tangential_strain_rate[_qp] = gamma_t_rate;
  _contact_tangential_slip_rate[_qp] = slip_velocity;
  _contact_tangential_stress[_qp] = 0.0;
  _contact_friction_coefficient[_qp] = 0.0;
  _contact_sliding[_qp] = 0.0;
  _contact_state_variable[_qp] = _contact_state_variable_old[_qp];
  _contact_cumulative_slip[_qp] = _contact_cumulative_slip_old[_qp];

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

  if (_friction_model != "none" && closure > 0.0)
  {
    const Real mu_eff = _friction_model == "elastic"
                            ? 0.0
                            : std::max(computeFrictionCoefficient(
                                           slip_velocity, _contact_state_variable_old[_qp]),
                                       0.0);
    const Point n = computeCurrentNormal(F, N0);
    const Point traction = _stress[_qp] * n;
    const Real sigma_n = std::max(-(traction * n), 0.0);
    const Real tau_limit = mu_eff * sigma_n;
    const Real tau_trial = _contact_tangential_penalty_stiffness[_qp] * gamma_t;

    _contact_friction_coefficient[_qp] = mu_eff;

    if (_friction_model != "elastic" && std::abs(tau_trial) > tau_limit)
    {
      _contact_tangential_stress[_qp] = (tau_trial >= 0.0 ? 1.0 : -1.0) * tau_limit;
      _contact_sliding[_qp] = 1.0;
    }
    else
      _contact_tangential_stress[_qp] = tau_trial;

    if (_friction_model == "rate-and-state" && _dt > 0.0)
    {
      _contact_state_variable[_qp] =
          computeUpdatedRateStateVariable(_contact_state_variable_old[_qp], slip_velocity);
      _contact_cumulative_slip[_qp] =
          _contact_cumulative_slip_old[_qp] + slip_velocity * _dt;
    }
  }

  _biot_coefficient[_qp] = 0.0;
  _mixture_gravity_term[_qp] = RealVectorValue(0.0, 0.0, 0.0);
}
