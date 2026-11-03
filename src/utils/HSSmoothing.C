/****************************************************************/
/*     REDBACK - Rock mEchanics with Dissipative feedBACKs      */
/*            See LICENSE for full restrictions                 */
/****************************************************************/

#include "HSSmoothing.h"

// The exponentials are evaluated relative to the largest (smallest) eigenvalue to avoid overflow.

namespace
{
/// softmax weights w_k = dS3/ds_k
std::vector<Real>
smoothMaxWeights(const std::vector<Real> & eig, Real delta)
{
  std::vector<Real> w(3);
  Real sum = 0.0;
  for (const auto k : make_range(3))
  {
    w[k] = std::exp((eig[k] - eig[2]) / delta);
    sum += w[k];
  }
  for (auto & wk : w)
    wk /= sum;
  return w;
}

/// softmax weights u_k = dS1/ds_k
std::vector<Real>
smoothMinWeights(const std::vector<Real> & eig, Real delta)
{
  std::vector<Real> u(3);
  Real sum = 0.0;
  for (const auto k : make_range(3))
  {
    u[k] = std::exp((eig[0] - eig[k]) / delta);
    sum += u[k];
  }
  for (auto & uk : u)
    uk /= sum;
  return u;
}

/// d2S3 / ds_k ds_l
Real
d2max(unsigned int k, unsigned int l, const std::vector<Real> & wmax, Real delta)
{
  return ((k == l ? wmax[k] : 0.0) - wmax[k] * wmax[l]) / delta;
}

/// d2S1 / ds_k ds_l
Real
d2min(unsigned int k, unsigned int l, const std::vector<Real> & wmin, Real delta)
{
  return -((k == l ? wmin[k] : 0.0) - wmin[k] * wmin[l]) / delta;
}

/// eigenprojection n_k = v_k v_k (vec: eigenvectors in columns)
RankTwoTensor
projection(const RankTwoTensor & vec, unsigned int k)
{
  return RankTwoTensor::outerProduct(vec.column(k), vec.column(k));
}

/**
 * d r / d sigma for r = sum_k psi_k n_k, given h_kl = d psi_k / d s_l; the rotation coefficient
 * uses the limit h_kk - h_kl when |s_k - s_l| <= gap_tol
 */
RankFourTensor
isotropicDerivative(const std::vector<Real> & eig,
                    const RankTwoTensor & vec,
                    const std::vector<Real> & psi,
                    const std::vector<std::vector<Real>> & h,
                    Real gap_tol)
{
  std::vector<RankTwoTensor> n(3);
  for (const auto k : make_range(3))
    n[k] = projection(vec, k);

  RankFourTensor dr;
  for (const auto k : make_range(3))
    for (const auto l : make_range(3))
      dr += h[k][l] * n[k].outerProduct(n[l]);

  // rotation of the eigenvectors: (psi_k - psi_l) / (s_k - s_l) 2 W_kl W_kl, W_kl = sym(v_k v_l)
  for (const auto k : make_range(3))
    for (const auto l : make_range(k + 1, 3))
    {
      const Real gap = eig[k] - eig[l];
      const Real coef = std::abs(gap) > gap_tol ? (psi[k] - psi[l]) / gap : h[k][k] - h[k][l];
      const RankTwoTensor w = 0.5 * (RankTwoTensor::outerProduct(vec.column(k), vec.column(l)) +
                                     RankTwoTensor::outerProduct(vec.column(l), vec.column(k)));
      dr += (2.0 * coef) * w.outerProduct(w);
    }
  return dr;
}
} // namespace

namespace HSSmoothing
{
Real
smoothMax(const std::vector<Real> & eig, Real delta)
{
  Real sum = 0.0;
  for (const auto k : make_range(3))
    sum += std::exp((eig[k] - eig[2]) / delta);
  return eig[2] + delta * std::log(sum / 3.0);
}

Real
smoothMin(const std::vector<Real> & eig, Real delta)
{
  Real sum = 0.0;
  for (const auto k : make_range(3))
    sum += std::exp((eig[0] - eig[k]) / delta);
  return eig[0] - delta * std::log(sum / 3.0);
}

RankTwoTensor
dSmoothMax(const std::vector<Real> & eig, const RankTwoTensor & vec, Real delta)
{
  const std::vector<Real> w = smoothMaxWeights(eig, delta);
  RankTwoTensor d;
  for (const auto k : make_range(3))
    d += w[k] * projection(vec, k);
  return d;
}

RankTwoTensor
dSmoothMin(const std::vector<Real> & eig, const RankTwoTensor & vec, Real delta)
{
  const std::vector<Real> u = smoothMinWeights(eig, delta);
  RankTwoTensor d;
  for (const auto k : make_range(3))
    d += u[k] * projection(vec, k);
  return d;
}

// Eigenvalues closer than 1e-8 delta are treated as equal in isotropicDerivative: the weights vary
// over delta, so the limit h_kk - h_kl of the rotation coefficient is then exact to O(1e-8).

RankFourTensor
d2SmoothMax(const std::vector<Real> & eig, const RankTwoTensor & vec, Real delta)
{
  const std::vector<Real> w = smoothMaxWeights(eig, delta);
  std::vector<std::vector<Real>> h(3, std::vector<Real>(3));
  for (const auto k : make_range(3))
    for (const auto l : make_range(3))
      h[k][l] = d2max(k, l, w, delta);
  return isotropicDerivative(eig, vec, w, h, 1e-8 * delta);
}

RankFourTensor
d2SmoothMin(const std::vector<Real> & eig, const RankTwoTensor & vec, Real delta)
{
  const std::vector<Real> u = smoothMinWeights(eig, delta);
  std::vector<std::vector<Real>> h(3, std::vector<Real>(3));
  for (const auto k : make_range(3))
    for (const auto l : make_range(3))
      h[k][l] = d2min(k, l, u, delta);
  return isotropicDerivative(eig, vec, u, h, 1e-8 * delta);
}
} // namespace HSSmoothing
