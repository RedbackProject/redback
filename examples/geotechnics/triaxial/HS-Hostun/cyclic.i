# Drained cyclic triaxial test on dense Hostun sand, HSsmall with cap
# PLAXIS 2D Material Models Manual, Section 17.3, Tables 17-2 and 17-3, Figure 17-19

sigma3 = 300e3
q_amp = 100e3
p_ref = 100e3
Eur_ref = 90e6
nu_ur = 0.2
m = 0.5
phi = 41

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
    generate_output = 'stress_xx stress_zz strain_zz'
  []
[]

[Functions]
  [deviator]
    type = PiecewiseLinear
    x = '0 1 2 3 4 5'
    y = '0 1 -1 1 -1 1'
    scale_factor = ${q_amp}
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
    [confining]
      boundary = 'right top front'
      factor = ${sigma3}
      use_displaced_mesh = false
    []
    [deviator]
      boundary = front
      function = deviator
      use_displaced_mesh = false
    []
  []
[]

[UserObjects]
  [hs]
    type = SolidMechanicsPlasticHSShear
    E50_ref = 37e6
    Eur_ref = ${Eur_ref}
    p_ref = ${p_ref}
    m = ${m}
    cohesion = 0
    friction_angle = ${phi}
    dilation_angle = 14
    failure_ratio = 0.9
    min_confining_stress = 10e3
    yield_function_tolerance = 1e-3
    internal_constraint_tolerance = 1e-10
  []
  [cap]
    type = SolidMechanicsPlasticHSCap
    # Calibrated on a primary oedometer test with Eoed_ref = 29.6 MPa and K0_nc = 0.34
    M = 2.306538
    Ks_over_Kc = 1.919437
    Eur_ref = ${Eur_ref}
    nu_ur = ${nu_ur}
    p_ref = ${p_ref}
    m = ${m}
    cohesion = 0
    friction_angle = ${phi}
    pp0 = ${sigma3}
    yield_function_tolerance = 1e-3
    internal_constraint_tolerance = 1e-10
  []
[]

[Materials]
  [elasticity]
    type = ComputeHSSmallElasticityTensor
    Eur_ref = ${Eur_ref}
    nu_ur = ${nu_ur}
    p_ref = ${p_ref}
    m = ${m}
    cohesion = 0
    friction_angle = ${phi}
    min_confining_stress = 10e3
    G0_ref = 112.5e6
    gamma_07 = 2e-4
  []
  [stress]
    type = ComputeHSSmallMultiPlasticityStress
    initial_stress = '-${sigma3} 0 0  0 -${sigma3} 0  0 0 -${sigma3}'
    plastic_models = 'hs cap'
    ep_plastic_tolerance = 1e-10
    max_NR_iterations = 50
    # The default 'optimized' scheme fails at the shear-cap corner
    deactivation_scheme = safe
    min_stepsize = 1e-4
    tangent_operator = nonlinear
    perform_finite_strain_rotations = false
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
  [e_zz]
    type = ElementAverageValue
    variable = strain_zz
    outputs = none
  []
  [eps1]
    type = ParsedPostprocessor
    expression = '-e_zz'
    pp_names = e_zz
  []
  [q]
    type = ParsedPostprocessor
    expression = '(s_xx - s_zz) / 1e3'
    pp_names = 's_xx s_zz'
  []
[]

[Preconditioning]
  [smp]
    type = SMP
    full = true
  []
[]

[Executioner]
  type = Transient
  solve_type = NEWTON
  petsc_options_iname = '-pc_type'
  petsc_options_value = 'lu'
  nl_abs_tol = 1e-6
  nl_rel_tol = 1e-10
  nl_max_its = 20
  dt = 0.01
  end_time = 5
[]

[Outputs]
  csv = true
[]
