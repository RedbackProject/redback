#pragma once

#include "RedbackStressDivergenceTensors.h"

/**
 * Stress-divergence operator with evolving scalar TFEM scaling.
 *
 * Only mechanical stress residuals and displacement Jacobians are tempered.
 * Gravity remains an ordinary body-force contribution.
 */
class TemperedRedbackStressDivergenceTensors : public RedbackStressDivergenceTensors
{
public:
  static InputParameters validParams();
  TemperedRedbackStressDivergenceTensors(const InputParameters & parameters);

protected:
  virtual Real computeQpResidual() override;
  virtual Real computeQpJacobian() override;
  virtual Real computeQpOffDiagJacobian(unsigned int jvar) override;

  Real temperingJacobian(unsigned int component);
  const MaterialProperty<Real> & _tfem_diffusion;
  const MaterialProperty<Real> & _jacobian_ratio;
  const MaterialProperty<RealVectorValue> & _geometry_displacements;
  const MaterialProperty<RealVectorValue> & _contact_displacements;
};
