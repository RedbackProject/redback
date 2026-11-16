
/****************************************************************/
/*               DO NOT MODIFY THIS HEADER                      */
/*     REDBACK - Rock mEchanics with Dissipative feedBACKs      */
/*                                                              */
/*              (c) 2014 CSIRO and UNSW Australia               */
/*                   ALL RIGHTS RESERVED                        */
/*                                                              */
/*            Prepared by CSIRO and UNSW Australia              */
/*                                                              */
/*            See COPYRIGHT for full restrictions               */
/****************************************************************/

#pragma once

#include "Material.h"
#include "RankTwoTensor.h"
#include "RankFourTensor.h"

class Function;

class ContactMaterial : public Material
{
public:
  static InputParameters validParams();
  ContactMaterial(const InputParameters & parameters);

protected:
  enum class ContactTopology
  {
    Interface,
    Embedded,
    Invalid
  };

  struct ContactTopologyInfo
  {
    ContactTopology topology;
    Point normal;
  };

  virtual void computeQpProperties() override;
  virtual void initQpStatefulProperties() override;
  RankTwoTensor computeDeformationGradient() const;
  virtual RankTwoTensor computeCauchyStress(const RankTwoTensor & F) const;
  virtual RankFourTensor computeNumericalTangent(const RankTwoTensor & F) const;

  ContactTopologyInfo classifyTopology() const;
  virtual RankTwoTensor computeEmbeddedCauchyStress(const RankTwoTensor & F) const;
  Point computeTangent(const Point & N0) const;
  Point computeCurrentNormal(const RankTwoTensor & F, const Point & N0) const;
  Point computeCurrentTangent(const RankTwoTensor & F, const Point & S0) const;

  Real computeElementHeight(const Point & N0) const;
  Real computeReferenceTangentialStrain(const RankTwoTensor & C,
                                        const Point & N0,
                                        const Point & S0) const;
  Real computeTangentialStrainRate(const Real gamma_t) const;
  Real computeTangentialSlipVelocity(const Real tangential_strain_rate,
                                     const Real h0) const;
  virtual Real computePenaltyStiffness(const Real penalty_scale, const Real h0) const;
  Real computeFrictionCoefficient(const Real slip_velocity,
                                  const Real state_variable) const;
  Real computeUpdatedRateStateVariable(const Real state_variable,
                                       const Real slip_velocity) const;

protected:
  const VariableGradient & _grad_disp_x;
  const VariableGradient & _grad_disp_y;
  const VariableGradient & _grad_disp_z;

  const unsigned int _dim;
  const Real _youngs_modulus_iso;
  const Real _poisson_ratio_iso;

  const Real _k_n;
  const Real _k_t;
  const Real _contact_exponent;
  const Real _neighbor_youngs_modulus;
  const Real _max_penalty_to_bulk_ratio;

  const MooseEnum _h0_method;
  const MooseEnum _contact_measure;
  const MooseEnum _friction_model;
  const MooseEnum _rate_state_evolution;

  const Real _friction_coefficient;
  const Real _friction_coefficient_static;
  const Real _friction_coefficient_dynamic;
  const Real _friction_reference_velocity;
  const Real _rate_state_a;
  const Real _rate_state_b;
  const Real _rate_state_dc;
  const Real _rate_state_state_initial;
  const Real _cumulative_slip_initial;
  const Function * const _initial_rate_state_variable;
  const Function * const _initial_cumulative_slip;

  const Real _tangent_perturbation;

  MaterialProperty<RankTwoTensor> & _stress;
  MaterialProperty<RankFourTensor> & _Jacobian_mult;
  MaterialProperty<RankTwoTensor> & _strain;

  MaterialProperty<Real> & _biot_coefficient;
  MaterialProperty<RealVectorValue> & _mixture_gravity_term;

  MaterialProperty<Real> & _lambda_n;
  MaterialProperty<Real> & _J4;
  MaterialProperty<Real> & _closure;
  MaterialProperty<Real> & _closure_gap;
  MaterialProperty<Real> & _h_current;
  MaterialProperty<Real> & _h0;
  MaterialProperty<Real> & _h0_current;
  MaterialProperty<Real> & _contact_normal_penalty_stiffness;
  MaterialProperty<Real> & _contact_tangential_penalty_stiffness;
  MaterialProperty<Real> & _contact_constitutive_tangent_norm;
  MaterialProperty<Real> & _contact_tangential_strain;
  const MaterialProperty<Real> & _contact_tangential_strain_old;
  MaterialProperty<Real> & _contact_tangential_strain_rate;
  MaterialProperty<Real> & _contact_tangential_slip_rate;
  MaterialProperty<Real> & _contact_tangential_stress;
  MaterialProperty<Real> & _contact_friction_coefficient;
  MaterialProperty<Real> & _contact_sliding;
  MaterialProperty<Real> & _contact_state_variable;
  const MaterialProperty<Real> & _contact_state_variable_old;
  MaterialProperty<Real> & _contact_cumulative_slip;
  const MaterialProperty<Real> & _contact_cumulative_slip_old;
};
