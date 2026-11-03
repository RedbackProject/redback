/****************************************************************/
/*     REDBACK - Rock mEchanics with Dissipative feedBACKs      */
/*            See LICENSE for full restrictions                 */
/****************************************************************/

#pragma once

#include "RankTwoTensor.h"
#include "RankFourTensor.h"

/**
 * Smooth extreme principal stresses used by the Hardening Soil plastic models:
 *   S3 = d ln(mean_k exp(s_k / d)),  S1 = -d ln(mean_k exp(-s_k / d)),
 * with s_k the principal stresses and d the smoothing length, and their first and second
 * derivatives with respect to the stress.
 */
namespace HSSmoothing
{
/// S3, the smooth maximum of the ascending principal stresses eig
Real smoothMax(const std::vector<Real> & eig, Real delta);

/// S1, the smooth minimum of the ascending principal stresses eig
Real smoothMin(const std::vector<Real> & eig, Real delta);

/// dS3 / dsigma = sum_k w_k n_k (vec: eigenvectors in columns)
RankTwoTensor dSmoothMax(const std::vector<Real> & eig, const RankTwoTensor & vec, Real delta);

/// dS1 / dsigma = sum_k u_k n_k
RankTwoTensor dSmoothMin(const std::vector<Real> & eig, const RankTwoTensor & vec, Real delta);

/// d2S3 / dsigma dsigma
RankFourTensor d2SmoothMax(const std::vector<Real> & eig, const RankTwoTensor & vec, Real delta);

/// d2S1 / dsigma dsigma
RankFourTensor d2SmoothMin(const std::vector<Real> & eig, const RankTwoTensor & vec, Real delta);
} // namespace HSSmoothing
