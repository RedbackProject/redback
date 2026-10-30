#pragma once

#include "CompressionOnlyContactMaterial.h"

/** Deprecated compatibility name for CompressionOnlyContactMaterial. */
class AreaStiffenedCompressionOnlyMaterial : public CompressionOnlyContactMaterial
{
public:
  static InputParameters validParams();
  AreaStiffenedCompressionOnlyMaterial(const InputParameters & parameters);
};
