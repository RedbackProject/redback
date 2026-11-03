# Stress-controlled triaxial cycle q = 0 -> 100 -> -100 -> 100 kPa at a constant cell pressure of
# 300 kPa with the shear surface (dilatancy = hssmall) and ComputeHSSmallElasticityTensor.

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
  [q_fn]
    type = PiecewiseLinear
    x = '0 1 21 61 101'
    y = '0 0 100e3 -100e3 100e3'
  []
  [s_a] # axial pressure
    type = ParsedFunction
    expression = '300e3 + q'
    symbol_names = q
    symbol_values = q_fn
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
    [cell]
      boundary = 'right top'
      factor = 300e3
      use_displaced_mesh = false
    []
    [axial]
      boundary = front
      function = s_a
      use_displaced_mesh = false
    []
  []
[]

[UserObjects]
  [hs]
    type = SolidMechanicsPlasticHSShear
    E50_ref = 37e6
    Eur_ref = 90e6
    p_ref = 100e3
    m = 0.5
    friction_angle = 41
    dilation_angle = 14
    failure_ratio = 0.9
    min_confining_stress = 10e3
    dilatancy = hssmall
    yield_function_tolerance = 1e-3
    internal_constraint_tolerance = 1e-10
  []
[]

[Materials]
  [elasticity]
    type = ComputeHSSmallElasticityTensor
    G0_ref = 112.5e6
    gamma_07 = 2e-4
    Eur_ref = 90e6
    nu_ur = 0.2
    p_ref = 100e3
    m = 0.5
    friction_angle = 41
    min_confining_stress = 10e3
  []
  [ini_stress]
    type = ComputeEigenstrainFromInitialStress
    initial_stress = '-300e3 0 0  0 -300e3 0  0 0 -300e3'
    eigenstrain_name = ini_stress
  []
  [stress]
    type = ComputeMultiPlasticityStress
    plastic_models = hs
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
[]

[AuxKernels]
  [gamma_p]
    type = MaterialStdVectorAux
    property = plastic_internal_parameter
    index = 0
    variable = gamma_p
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
  [eps_a] # axial strain, compression positive
    type = ParsedPostprocessor
    expression = '-e_zz'
    pp_names = 'e_zz'
  []
  [q] # deviator sigma_a - sigma_r, compression positive
    type = ParsedPostprocessor
    expression = 's_xx - s_zz'
    pp_names = 's_xx s_zz'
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
  end_time = 101
[]

[Outputs]
  csv = true
[]
