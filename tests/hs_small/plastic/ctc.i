# Drained triaxial compression at constant cell pressure with the Hardening Soil shear surface;
# elasticity, dilatancy rule, sand and strain path set in `tests`. Dense Hostun sand at 300 kPa by
# default.

p0 = 300e3
E50 = 37e6
Eur = 90e6
m = 0.5
phi = 41
psi = 14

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
  [eps_a_fn] # axial strain, compression positive
    type = PiecewiseLinear
    x = '0 1 21 39'
    y = '0 0 0.01 0.1'
  []
  [u_axial]
    type = ParsedFunction
    expression = '-eps_a'
    symbol_names = eps_a
    symbol_values = eps_a_fn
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
  [z1]
    type = FunctionDirichletBC
    variable = disp_z
    boundary = front
    function = u_axial
  []
  [Pressure]
    [cell]
      boundary = 'right top'
      factor = ${p0}
      use_displaced_mesh = false
    []
  []
[]

[UserObjects]
  [hs]
    type = SolidMechanicsPlasticHSShear
    E50_ref = ${E50}
    Eur_ref = ${Eur}
    p_ref = 100e3
    m = ${m}
    friction_angle = ${phi}
    dilation_angle = ${psi}
    failure_ratio = 0.9
    min_confining_stress = 10e3
    yield_function_tolerance = 1e-3
    internal_constraint_tolerance = 1e-10
  []
[]

[Materials]
  [elasticity]
    type = ComputeHSElasticityTensor
    Eur_ref = ${Eur}
    nu_ur = 0.2
    p_ref = 100e3
    m = ${m}
    friction_angle = ${phi}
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
  dt = 0.5
  end_time = 39
[]

[Outputs]
  csv = true
[]
