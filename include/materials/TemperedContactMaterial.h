#pragma once

#include "ContactMaterial.h"

/**
 * Physical compression-only third-medium contact law.
 *
 * k_n is a constitutive stress scale and is not divided by element height.
 * The default response has zero tensile strength and zero tangential
 * stiffness. Any FE-level TFEM regularisation is deliberately external.
 */
class TemperedContactMaterial : public ContactMaterial
{
public:
  static InputParameters validParams();
  TemperedContactMaterial(const InputParameters & parameters);

protected:
  enum class TemperedContactTopology
  {
    Floating,
    SingleInterface,
    Corner,
    FullyEmbedded
  };

  struct TemperedContactTopologyInfo
  {
    TemperedContactTopology topology;
    Point normal;
    unsigned int n_bulk_faces;
    unsigned int n_faces;
  };

  virtual void computeQpProperties() override;
  virtual RankTwoTensor computeCauchyStress(const RankTwoTensor & F) const override;
  RankFourTensor computeNumericalTangent(const RankTwoTensor & F) const override;
  virtual Real currentPenaltyDerivative(Real penalty, Real h0, Real relative_height) const;
  virtual Real computePenaltyStiffness(const Real penalty_scale, const Real h0) const override;
  virtual Real computeCurrentPenaltyStiffness(const Real penalty_scale,
                                              const Real h0,
                                              const Real relative_height) const;

  TemperedContactTopologyInfo classifyTemperedTopology() const;
  bool usesDirectionalResponse(const TemperedContactTopology topology) const;
  Real topologyId(const TemperedContactTopology topology) const;
  Point computeReferenceTangentialStrainVector(const RankTwoTensor & C, const Point & N0) const;

  Real initialClosure() const;
  const Function & _initial_contact_closure;

  MaterialProperty<RealVectorValue> & _displacement_variables;
  MaterialProperty<Real> & _contact_topology_id;
  MaterialProperty<Real> & _contact_bulk_face_count;
  MaterialProperty<Real> & _contact_face_count;
  MaterialProperty<RealVectorValue> & _contact_reference_normal;
  MaterialProperty<Real> & _incremental_deformation_jacobian;
  MaterialProperty<Real> & _current_element_jacobian;
};
