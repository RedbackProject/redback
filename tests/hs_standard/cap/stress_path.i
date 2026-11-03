# Stress-controlled axisymmetric paths (axial stress s_a, radial stress s_r) from a normally
# consolidated state, with the Hardening Soil shear and cap surfaces. Loose Hostun sand.

p0 = 100e3
Eur = 60e6
m = 0.65
KsKc = 2.110554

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
    generate_output = 'stress_xx stress_zz strain_xx strain_yy strain_zz'
  []
[]

[Functions]
  [s_r_fn] # radial pressure (Pa, compression positive)
    type = PiecewiseLinear
    x = '0 1 13 21 29 45'
    y = '${p0} ${p0} 400e3 200e3 400e3 800e3'
  []
  [s_a_fn] # axial pressure (Pa, compression positive)
    type = PiecewiseLinear
    x = '0 1 13 21 29 45'
    y = '${p0} ${p0} 400e3 200e3 400e3 800e3'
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
    [radial]
      boundary = 'right top'
      function = s_r_fn
      use_displaced_mesh = false
    []
    [axial]
      boundary = front
      function = s_a_fn
      use_displaced_mesh = false
    []
  []
[]

[UserObjects]
  [hs]
    type = SolidMechanicsPlasticHSShear
    E50_ref = 20e6
    Eur_ref = ${Eur}
    p_ref = 100e3
    m = ${m}
    friction_angle = 34
    dilation_angle = 0
    failure_ratio = 0.9
    min_confining_stress = 10e3
    yield_function_tolerance = 1e-3
    internal_constraint_tolerance = 1e-10
  []
  [cap]
    type = SolidMechanicsPlasticHSCap
    M = 1.238014
    Ks_over_Kc = ${KsKc}
    Eur_ref = ${Eur}
    nu_ur = 0.2
    p_ref = 100e3
    m = ${m}
    friction_angle = 34
    pp0 = ${p0}
    yield_function_tolerance = 1e-3
    internal_constraint_tolerance = 1e-10
  []
  [cap_beta] # same cap with beta = (Ks/Kc - 1) p_ref / Ks_ref instead of Ks/Kc (test iso_beta)
    type = SolidMechanicsPlasticHSCap
    M = 1.238014
    beta = ${fparse (KsKc - 1) * 100e3 * 3 * (1 - 2 * 0.2) / Eur}
    p_ref = 100e3
    m = ${m}
    friction_angle = 34
    pp0 = ${p0}
    yield_function_tolerance = 1e-3
    internal_constraint_tolerance = 1e-10
  []
  inactive = cap_beta
[]

[Materials]
  [elasticity]
    type = ComputeHSElasticityTensor
    Eur_ref = ${Eur}
    nu_ur = 0.2
    p_ref = 100e3
    m = ${m}
    friction_angle = 34
    min_confining_stress = 10e3
  []
  [ini_stress]
    type = ComputeEigenstrainFromInitialStress
    initial_stress = '-${p0} 0 0  0 -${p0} 0  0 0 -${p0}'
    eigenstrain_name = ini_stress
  []
  [stress]
    type = ComputeMultiPlasticityStress
    plastic_models = 'hs cap'
    deactivation_scheme = safe
    ep_plastic_tolerance = 1e-10
    tangent_operator = nonlinear
    perform_finite_strain_rotations = false
  []
[]

[AuxVariables]
  [gamma_p]
    order = CONSTANT
    family = MONOMIAL
  []
  [eps_vc]
    order = CONSTANT
    family = MONOMIAL
  []
[]

[AuxKernels]
  [gamma_p]
    type = MaterialStdVectorAux
    property = plastic_internal_parameter
    index = 0
    variable = gamma_p
  []
  [eps_vc]
    type = MaterialStdVectorAux
    property = plastic_internal_parameter
    index = 1
    variable = eps_vc
  []
[]

[Postprocessors]
  [s_xx]
    type = ElementAverageValue
    variable = stress_xx
    outputs = none
  []
  [s_zz]
    type = ElementAverageValue
    variable = stress_zz
    outputs = none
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
  [s_a] # axial stress, compression positive
    type = ParsedPostprocessor
    expression = '-s_zz'
    pp_names = 's_zz'
  []
  [s_r] # radial stress, compression positive
    type = ParsedPostprocessor
    expression = '-s_xx'
    pp_names = 's_xx'
  []
  [q] # deviator sigma_a - sigma_r, compression positive
    type = ParsedPostprocessor
    expression = 's_xx - s_zz'
    pp_names = 's_xx s_zz'
  []
  [p] # mean stress, compression positive
    type = ParsedPostprocessor
    expression = '-(2 * s_xx + s_zz) / 3'
    pp_names = 's_xx s_zz'
  []
  [eps_a] # axial strain, compression positive
    type = ParsedPostprocessor
    expression = '-e_zz'
    pp_names = 'e_zz'
  []
  [eps_r] # radial strain, compression positive
    type = ParsedPostprocessor
    expression = '-e_xx'
    pp_names = 'e_xx'
  []
  [eps_v] # volumetric strain, dilation positive (PLAXIS sign)
    type = ParsedPostprocessor
    expression = 'e_xx + e_yy + e_zz'
    pp_names = 'e_xx e_yy e_zz'
  []
  [gamma_p]
    type = ElementAverageValue
    variable = gamma_p
  []
  [eps_vc]
    type = ElementAverageValue
    variable = eps_vc
  []
  [pp] # Eqn 6-27 integrated (c = 0): pp^(1-m) = pp0^(1-m) + (1-m) eps_vc / (H p_ref^m)
    type = ParsedPostprocessor
    expression = '(pp0^(1 - m) + (1 - m) * eps_vc * Ksref / ((KsKc - 1) * pref^m))^(1 / (1 - m))'
    pp_names = 'eps_vc'
    constant_names = 'pp0 m pref Ksref KsKc'
    constant_expressions = '${p0} ${m} 100e3 ${fparse Eur / (3 * (1 - 2 * 0.2))} ${KsKc}'
  []
  [nl_its]
    type = NumNonlinearIterations
    outputs = console
  []
[]

[Executioner]
  type = Transient
  solve_type = NEWTON
  petsc_options_iname = '-pc_type'
  petsc_options_value = 'lu'
  nl_abs_tol = 1e-6
  nl_rel_tol = 1e-12
  nl_max_its = 30
  dt = 1
  end_time = 45
[]

[Outputs]
  csv = true
[]
