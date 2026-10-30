#pragma once

#include "Material.h"

/** Evolving scalar tempering min(1, J_ref det(F) / J_min) on reference simplices.
 * J_min has units of area (2D) or volume (3D), including the simplex factor.
 * The saturated branch, including equality, has zero tempering derivative.
 */
class TFEMGeometryMaterial : public Material
{
public:
  static InputParameters validParams();
  TFEMGeometryMaterial(const InputParameters & parameters);

protected:
  virtual void computeQpProperties() override;

  Real computeReferenceJacobian() const;
  const Real _J_min;
  const VariableGradient & _grad_disp_x;
  const VariableGradient & _grad_disp_y;
  const VariableGradient & _grad_disp_z;
  MaterialProperty<RealVectorValue> & _displacement_variables;
  MaterialProperty<Real> & _current_tfem_jacobian;

  MaterialProperty<Real> & _reference_element_jacobian;
  MaterialProperty<Real> & _minimum_element_jacobian;
  // Current/reference-simplex Jacobian ratio: J_ref det(F) / J_min (evolves with u).
  MaterialProperty<Real> & _jacobian_ratio;
  MaterialProperty<Real> & _tfem_diffusion;
  // Compatibility output alias; new inputs should use tfem_diffusion.
  MaterialProperty<Real> & _tempering_factor;
};
