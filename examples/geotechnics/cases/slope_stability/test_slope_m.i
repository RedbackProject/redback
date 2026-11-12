# slope_stability: factor of safety of a homogeneous slope by the shear strength reduction method.
# Plane strain, slope of height 10 m at 30 deg, Mohr-Coulomb, gravity loading.
# The cohesion and the tangents of the friction and dilation angles are divided by the strength
# reduction factor F = 1 + t (SolidMechanicsHardeningTime). The factor of safety is the value of F
# at which the solve stops converging and the crest displacement diverges.

[Mesh]
  [file]
    type = FileMeshGenerator
    file = slope1.msh # sidesets left/bottom/right/top/slope/foot
  []
[]

[GlobalParams]
  displacements = 'disp_x disp_y'
[]

[Physics/SolidMechanics/QuasiStatic]
  [all]
    strain = SMALL
    incremental = true
    add_variables = true
    generate_output = 'stress_xx stress_yy stress_xy strain_xx strain_yy strain_xy plastic_strain_xx plastic_strain_yy plastic_strain_xy secondinv_strain'
  []
[]

[Kernels]
  [gravity_y]
    type = Gravity
    variable = disp_y
    value = -9.81 # m/s2
  []
[]

[BCs]
  [fix_x]
    type = DirichletBC
    variable = disp_x
    boundary = 'left right bottom'
    value = 0
  []
  [bottom_y]
    type = DirichletBC
    variable = disp_y
    boundary = bottom
    value = 0
  []
[]

[AuxVariables]
  [mc_int]
    order = CONSTANT
    family = MONOMIAL
  []
  [yield_fcn]
    order = CONSTANT
    family = MONOMIAL
  []
[]

[AuxKernels]
  [mc_int_auxk]
    type = MaterialStdVectorAux
    index = 0
    property = plastic_internal_parameter
    variable = mc_int
  []
  [yield_fcn_auxk]
    type = MaterialStdVectorAux
    index = 0
    property = plastic_yield_function
    variable = yield_fcn
  []
[]

[UserObjects]
  [mc_coh]
    type = SolidMechanicsHardeningTime
    value = 20e3 # c' (Pa)
  []
  [mc_phi]
    type = SolidMechanicsHardeningTime
    value = 25 # phi' (deg)
    convert_to_radians = true
    reduce_tangent = true
  []
  [mc_psi]
    type = SolidMechanicsHardeningTime
    value = 25 # psi (deg), associated flow
    convert_to_radians = true
    reduce_tangent = true
  []
  [mc]
    type = SolidMechanicsPlasticMohrCoulomb
    cohesion = mc_coh
    friction_angle = mc_phi
    dilation_angle = mc_psi
    mc_tip_smoother = 0
    mc_edge_smoother = 25 # deg
    yield_function_tolerance = 1E-3 # Pa
    internal_constraint_tolerance = 1E-8
  []
[]

[Materials]
  [elasticity_tensor]
    type = ComputeIsotropicElasticityTensor
    youngs_modulus = 20e6
    poissons_ratio = 0.3
  []
  [mc]
    type = ComputeMultiPlasticityStress
    ep_plastic_tolerance = 1E-7
    plastic_models = mc
    perform_finite_strain_rotations = false
    min_stepsize = 0.01
    ignore_failures = true
  []
  [density]
    type = GenericConstantMaterial
    prop_names = density
    prop_values = 1937 # kg/m3, unit weight 19 kN/m3
  []
[]

[Functions]
  [srf]
    type = ParsedFunction
    expression = '1 + t'
  []
[]

[Postprocessors]
  [srf] # strength reduction factor F
    type = FunctionValuePostprocessor
    function = srf
  []
  [crest_disp_x] # displacement of the crest (32.321, 20) (m)
    type = PointValue
    variable = disp_x
    point = '32.321 20 0'
  []
  [crest_disp_y]
    type = PointValue
    variable = disp_y
    point = '32.321 20 0'
  []
[]

[Preconditioning]
  [andy]
    type = SMP
    full = true
  []
[]

[Executioner]
  end_time = 3
  dt = 0.05
  # the time step is cut when a solve fails; the run stops at dtmin, which is the resolution of
  # the factor of safety
  dtmin = 0.01
  solve_type = NEWTON
  type = Transient

  line_search = 'basic'
  nl_abs_tol = 1e-3
  nl_rel_tol = 1e-5

  l_max_its = 30
  nl_max_its = 20

  petsc_options_iname = '-pc_type -pc_asm_overlap -sub_pc_type -ksp_type -ksp_gmres_restart'
  petsc_options_value = ' asm      2              lu            gmres     200'
[]

[Outputs]
  exodus = true
  csv = true
[]
