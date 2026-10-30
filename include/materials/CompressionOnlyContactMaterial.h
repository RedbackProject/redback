#pragma once

#include "ContactMaterial.h"

/** Memoryless frictionless unilateral contact material. */
class CompressionOnlyContactMaterial : public ContactMaterial
{
public:
  static InputParameters validParams();
  CompressionOnlyContactMaterial(const InputParameters & parameters);

protected:
  virtual void computeQpProperties() override;
  virtual RankTwoTensor computeCauchyStress(const RankTwoTensor & F) const override;
  virtual RankTwoTensor computeEmbeddedCauchyStress(const RankTwoTensor & F) const override;
  virtual Real computePenaltyStiffness(const Real penalty_scale, const Real h0) const override;

  Real computeEmbeddedThickness(const RankTwoTensor & F) const;
  Real computeInterfaceThickness(const RankTwoTensor & F,
                                 const ContactTopologyInfo & topology) const;

  const Real _contact_thickness_value;
  MaterialProperty<Real> & _reference_normal_thickness;
  MaterialProperty<Real> & _current_normal_thickness;
  MaterialProperty<Real> & _contact_thickness;
  MaterialProperty<Real> & _normalized_contact_thickness;
  MaterialProperty<Real> & _contact_normal_stretch;
  MaterialProperty<Real> & _contact_closure_output;
  MaterialProperty<Real> & _contact_normal_stress;
  MaterialProperty<Real> & _contact_active;
  MaterialProperty<Real> & _contact_topology;
};
