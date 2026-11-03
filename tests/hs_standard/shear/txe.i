# Stress-controlled triaxial extension at constant axial stress with the Hardening Soil shear
# surface, dense Hostun sand.

p0 = 300e3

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
  [lateral] # lateral pressure p0 + q
    type = PiecewiseLinear
    x = '0 1 17'
    y = '${p0} ${p0} ${fparse p0 + 800e3}'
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
    [lateral]
      boundary = 'right top'
      function = lateral
      use_displaced_mesh = false
    []
    [axial]
      boundary = front
      factor = ${p0}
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
    yield_function_tolerance = 1e-3
    internal_constraint_tolerance = 1e-10
  []
[]

[Materials]
  [elasticity]
    type = ComputeHSElasticityTensor
    Eur_ref = 90e6
    nu_ur = 0.2
    p_ref = 100e3
    m = 0.5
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
  [q] # deviator sigma_lat - sigma_ax, compression positive
    type = ParsedPostprocessor
    expression = 's_zz - s_xx'
    pp_names = 's_xx s_zz'
  []
  [eps_lat] # lateral strain, compression positive
    type = ParsedPostprocessor
    expression = '-e_xx'
    pp_names = 'e_xx'
  []
  [eps_ax] # axial strain, compression positive
    type = ParsedPostprocessor
    expression = '-e_zz'
    pp_names = 'e_zz'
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
  end_time = 17
[]

[Outputs]
  csv = true
[]
