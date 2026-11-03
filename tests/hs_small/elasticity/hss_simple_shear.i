# Strain-controlled simple shear cycle with ComputeHSSmallElasticityTensor (no stress dependence,
# m = 0).

p0 = 300e3
masing = 2
dt = 1

[Mesh]
  type = GeneratedMesh
  dim = 3
  nx = 2
  ny = 2
  nz = 2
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
    generate_output = 'stress_xz strain_xz stress_zz'
  []
[]

[Functions]
  [g_fn] # engineering shear strain gamma_xz
    type = PiecewiseLinear
    x = '0 1 21 61 101'
    y = '0 0 4e-4 -4e-4 4e-4'
  []
  [u_shear]
    type = ParsedFunction
    expression = 'g * z'
    symbol_names = g
    symbol_values = g_fn
  []
[]

[BCs]
  [ux]
    type = FunctionDirichletBC
    variable = disp_x
    boundary = 'left right bottom top back front'
    function = u_shear
  []
  [uy]
    type = DirichletBC
    variable = disp_y
    boundary = 'left right bottom top back front'
    value = 0
  []
  [uz]
    type = DirichletBC
    variable = disp_z
    boundary = 'left right bottom top back front'
    value = 0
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
    m = 0
    cohesion = 0
    friction_angle = 41
    min_confining_stress = 10e3
    G0_ref = 112.5e6
    gamma_07 = 2e-4
    masing_factor = ${masing}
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
  [tau] # shear stress sigma_xz
    type = ElementAverageValue
    variable = stress_xz
  []
  [e_xz]
    type = ElementAverageValue
    variable = strain_xz
    outputs = none
  []
  [g] # engineering shear strain 2 eps_xz
    type = ParsedPostprocessor
    expression = '2 * e_xz'
    pp_names = e_xz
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
