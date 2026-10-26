# ComputeHSElasticityTensor: drained isotropic compression and unloading, one element.
# Dense Hostun sand (PLAXIS Material Models Manual, Table 17-2): E_ur_ref = 90 MPa, nu_ur = 0.2,
# m = 0.5, c = 0, phi = 41 deg, p_ref = 100 kPa.
# Unit cube, rollers on x = 0, y = 0, z = 0, pressure p(t) on x, y, z = 1 (stress control).
# Initial isotropic stress p0 = 100 kPa (ComputeEigenstrainFromInitialStress) in the first step
# [0, 1], without loading. p goes 100 -> 500 kPa (t = 1 -> 11) -> 100 kPa (t = 11 -> 21).
# Isotropic stress: sigma'_3 = -p, so K(p) = E_ur_ref (p/p_ref)^m / (3 (1 - 2 nu_ur)).
# Exact ODE d eps_v = dp / K(p): eps_v = 2 sqrt(p_ref) (sqrt(p) - sqrt(p0)) / K_ref, path
# independent (eps_v = 0 again after unloading). The material uses the old stress (forward
# Euler: d eps_v = dp / K(p_old)); hs_check.py gives both.

p0 = 100e3
dt = 1

[Mesh]
  type = GeneratedMesh
  dim = 3
[]

[GlobalParams]
  displacements = 'disp_x disp_y disp_z'
[]

[Physics/SolidMechanics/QuasiStatic]
  [all]
    strain = SMALL
    incremental = true
    add_variables = true
    eigenstrain_names = ini_stress
    generate_output = 'stress_xx stress_yy stress_zz strain_xx strain_yy strain_zz'
  []
[]

[Functions]
  [p_fn] # applied pressure (Pa, compression positive)
    type = PiecewiseLinear
    x = '0 1 11 21'
    y = '${p0} ${p0} 500e3 ${p0}'
  []
[]

[BCs]
  [x0]
    type = DirichletBC
    variable = disp_x
    boundary = left
    value = 0
  []
  [y0]
    type = DirichletBC
    variable = disp_y
    boundary = bottom
    value = 0
  []
  [z0]
    type = DirichletBC
    variable = disp_z
    boundary = back
    value = 0
  []
  [Pressure]
    [load]
      boundary = 'right top front'
      function = p_fn
      use_displaced_mesh = false
    []
  []
[]

[UserObjects]
  [coh]
    type = SolidMechanicsHardeningConstant
    value = 1e3
  []
  [phi]
    type = SolidMechanicsHardeningConstant
    value = 41
    convert_to_radians = true
  []
  [psi]
    type = SolidMechanicsHardeningConstant
    value = 0
    convert_to_radians = true
  []
  [mc]
    type = SolidMechanicsPlasticMohrCoulomb
    cohesion = coh
    friction_angle = phi
    dilation_angle = psi
    mc_tip_smoother = 300
    mc_edge_smoother = 25
    yield_function_tolerance = 1e-3
    internal_constraint_tolerance = 1e-9
  []
[]

[Materials]
  [elasticity]
    type = ComputeHSElasticityTensor
    Eur_ref = 90e6
    nu_ur = 0.2
    p_ref = 100e3
    m = 0.5
    cohesion = 0
    friction_angle = 41
    min_confining_stress = 10e3
  []
  [ini_stress]
    type = ComputeEigenstrainFromInitialStress
    initial_stress = '-${p0} 0 0  0 -${p0} 0  0 0 -${p0}'
    eigenstrain_name = ini_stress
  []
  [stress]
    type = ComputeMultiPlasticityStress
    plastic_models = mc
    ep_plastic_tolerance = 1e-9
    tangent_operator = nonlinear
    perform_finite_strain_rotations = false
  []
[]

[AuxVariables]
  [E]
    order = CONSTANT
    family = MONOMIAL
  []
[]

[AuxKernels]
  [E]
    type = MaterialRealAux
    property = hs_youngs_modulus
    variable = E
  []
[]

[Postprocessors]
  [s_xx]
    type = ElementAverageValue
    variable = stress_xx
    outputs = none
  []
  [s_yy]
    type = ElementAverageValue
    variable = stress_yy
    outputs = none
  []
  [s_zz]
    type = ElementAverageValue
    variable = stress_zz
    outputs = none
  []
  [p] # mean effective stress, compression positive
    type = ParsedPostprocessor
    expression = '-(s_xx + s_yy + s_zz) / 3'
    pp_names = 's_xx s_yy s_zz'
  []
  [e_xx]
    type = ElementAverageValue
    variable = strain_xx
    outputs = none
  []
  [e_yy]
    type = ElementAverageValue
    variable = strain_yy
    outputs = none
  []
  [e_zz]
    type = ElementAverageValue
    variable = strain_zz
    outputs = none
  []
  [eps_v] # volumetric strain, compression positive
    type = ParsedPostprocessor
    expression = '-(e_xx + e_yy + e_zz)'
    pp_names = 'e_xx e_yy e_zz'
  []
  [E] # Young's modulus used in the step (from the old stress)
    type = ElementAverageValue
    variable = E
  []
[]

[Executioner]
  type = Transient
  solve_type = NEWTON
  petsc_options_iname = '-pc_type'
  petsc_options_value = 'lu'
  nl_abs_tol = 1e-6
  nl_rel_tol = 1e-10
  dt = ${dt}
  end_time = 21
[]

[Outputs]
  csv = true
[]
