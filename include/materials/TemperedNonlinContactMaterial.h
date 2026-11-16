#pragma once

#include "TemperedContactMaterial.h"

/**
 * Tempered contact law with absolute-current-height-dependent moduli.
 *
 * For h_current = h0 * lambda_h, the material uses
 *
 *   E_e = k * max(1, (reference_element_height / h_current)^p).
 *
 * At the same measured absolute height this gives the same modulus. A reference
 * reset can initialize closure q0=p_target/E_e(h0) to recover admissible stress.
 * Force preservation requires the external TFEM-aware reconstruction. Under
 * shear the directional height is a material-line stretch,
 * not necessarily perpendicular thickness. The inherited max_penalty_to_bulk_ratio provides
 * an optional upper cap.
 * Topology, unilateral response, friction, and TFEM regularisation are inherited
 * unchanged from TemperedContactMaterial.
 */
class TemperedNonlinContactMaterial : public TemperedContactMaterial
{
public:
  static InputParameters validParams();
  TemperedNonlinContactMaterial(const InputParameters & parameters);

protected:
  Real currentPenaltyDerivative(Real penalty, Real h0, Real relative_height) const override;
  virtual Real computePenaltyStiffness(const Real penalty_scale, const Real h0) const override;
  virtual Real computeCurrentPenaltyStiffness(const Real penalty_scale,
                                              const Real h0,
                                              const Real relative_height) const override;

  const Real _reference_element_height;
  const Real _height_stiffening_exponent;
};
