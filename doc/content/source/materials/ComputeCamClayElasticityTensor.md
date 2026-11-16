# ComputeCamClayElasticityTensor

!syntax description /Materials/ComputeCamClayElasticityTensor

## Description

Elasticity of the [Modified Cam Clay model](modified_cam_clay/index.md)
[!citep](roscoe1968generalized, wood1990soil): an isotropic elasticity tensor whose bulk modulus is
proportional to the effective mean pressure $p'$ (positive in compression),

\begin{equation}
K = \frac{p'}{\kappa^*} , \qquad \kappa^* = \frac{\kappa}{v_0} ,
\end{equation}

with a constant Poisson's ratio $\nu'$ (`poissons_ratio`), so that the shear modulus is also
proportional to $p'$. $\kappa^*$ (`kappa_star`) is the modified swelling index. It comes from the
unloading-reloading line, which soil mechanics writes in terms of the specific volume $v$, the
volume of soil per unit volume of solid grains:

\begin{equation}
v = v_0 - \kappa \ln \frac{p'}{p'_0} ,
\end{equation}

a line of slope $\kappa$ in the plane of $v$ and $\ln p'$. The grains are incompressible, so the
volume of solids is constant and the volume of soil is proportional to $v$. The volumetric strain
referred to the initial volume, positive in compression, is therefore
$\varepsilon_v = -(v - v_0) / v_0$, and dividing the unloading-reloading line by $v_0$ gives the
elastic volumetric strain in isotropic unloading and reloading,

\begin{equation}
\varepsilon_v^e = \frac{\kappa}{v_0} \ln \frac{p'}{p'_0} = \kappa^* \ln \frac{p'}{p'_0} ,
\end{equation}

whose derivative gives the bulk modulus,
$K = \mathrm d p' / \mathrm d \varepsilon_v^e = p' / \kappa^*$.

$p'$ is the mean pressure of the old stress, the converged stress of the previous step, so the
tensor is constant within a step and the tangent operator of the stress material is unchanged.
The logarithmic law is therefore integrated explicitly, and the elastic strains depend on the size
of the steps.

`min_pressure` is the lower limit of $p'$ in the bulk modulus, which would otherwise vanish at
zero pressure. The old stress is zero in the first step unless the stress material has an initial
stress, as [ComputeMultiPlasticityStressInitial](ComputeMultiPlasticityStressInitial.md).

With a constant Poisson's ratio and a pressure-dependent shear modulus the elasticity is not
conservative: a closed stress cycle can leave a small elastic strain.

The bulk modulus used in the tensor is the material property `cam_clay_bulk_modulus`.

## Example Input File Syntax

!listing examples/geotechnics/triaxial/MCC/triaxial.i block=Materials/elasticity

!syntax parameters /Materials/ComputeCamClayElasticityTensor

!syntax inputs /Materials/ComputeCamClayElasticityTensor

!syntax children /Materials/ComputeCamClayElasticityTensor

!bibtex bibliography
