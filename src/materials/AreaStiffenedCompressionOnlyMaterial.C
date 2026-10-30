#include "AreaStiffenedCompressionOnlyMaterial.h"

registerMooseObject("RedbackApp", AreaStiffenedCompressionOnlyMaterial);

InputParameters
AreaStiffenedCompressionOnlyMaterial::validParams()
{
  InputParameters params = CompressionOnlyContactMaterial::validParams();
  params.addClassDescription(
      "Deprecated compatibility name for the memoryless CompressionOnlyContactMaterial.");
  return params;
}

AreaStiffenedCompressionOnlyMaterial::AreaStiffenedCompressionOnlyMaterial(
    const InputParameters & parameters)
  : CompressionOnlyContactMaterial(parameters)
{
}
