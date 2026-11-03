# Strain-controlled triaxial unloading-reloading cycle at a constant cell pressure of 300 kPa with
# ComputeHSSmallElasticityTensor, dense Hostun sand.

p0 = 300e3
sa0 = 500e3 # initial axial stress (Pa, compression positive)
masing = 2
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
    generate_output = 'stress_xx stress_yy stress_zz strain_zz'
  []
[]

[Functions]
  [eps_a_fn] # axial strain, compression positive
    type = PiecewiseLinear
    x = '0 1 21 61 101'
    y = '0 0 2.5e-4 -2.5e-4 2.5e-4'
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
    type = ComputeHSSmallElasticityTensor
    Eur_ref = 90e6
    nu_ur = 0.2
    p_ref = 100e3
    m = 0.5
    cohesion = 0
    friction_angle = 41
    min_confining_stress = 10e3
    G0_ref = 112.5e6
    gamma_07 = 2e-4
    masing_factor = ${masing}
  []
  [ini_stress]
    type = ComputeEigenstrainFromInitialStress
    initial_stress = '-${p0} 0 0  0 -${p0} 0  0 0 -${sa0}'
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
  [gamma_hist]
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
  [gamma_hist]
    type = MaterialRealAux
    property = hs_gamma_hist
    variable = gamma_hist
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
  [sigma_3] # cell (lateral) stress, compression positive
    type = ParsedPostprocessor
    expression = '-s_xx'
    pp_names = 's_xx'
  []
  [q] # deviator sigma_a - sigma_r, compression positive
    type = ParsedPostprocessor
    expression = 's_xx - s_zz'
    pp_names = 's_xx s_zz'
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
  [E] # Young's modulus of the step (secant over the increment)
    type = ElementAverageValue
    variable = E
  []
  [gamma_hist] # projected strain history at the end of the step
    type = ElementAverageValue
    variable = gamma_hist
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
  end_time = 101
[]

[Outputs]
  csv = true
[]
