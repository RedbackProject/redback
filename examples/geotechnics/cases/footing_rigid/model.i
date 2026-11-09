# footing_rigid: PLAXIS 2D Tutorial 1, Case A (rigid circular footing on sand)
# Axisymmetric (x = r, y = z up, axis x = 0), drained, Mohr-Coulomb, prescribed settlement 0.05 m.
# Reference : total footing force ~ 588 kN at uy = -0.05 m.

[Mesh]
  [file]
    type = FileMeshGenerator
    file = mesh.msh # from mesh.py: block 'sand', sidesets bottom/left/right/top/footing
  []
  coord_type = RZ
  rz_coord_axis = Y # axis of revolution = y axis (x = 0)
[]

[Problem]
  extra_tag_vectors = 'ref'
[]

[GlobalParams]
  displacements = 'disp_x disp_y'
[]

[Variables]
  [disp_x]
    order = SECOND
  []
  [disp_y]
    order = SECOND
  []
[]

[Physics/SolidMechanics/QuasiStatic]
  [sand]
    strain = SMALL
    incremental = true
    extra_vector_tags = 'ref'
    generate_output = 'stress_xx stress_yy stress_zz stress_xy vonmises_stress plastic_strain_xx plastic_strain_yy plastic_strain_xy'
  []
[]

[Functions]
  [sv] # effective vertical stress (Pa, < 0)
    type = ParsedFunction
    expression = 'if(y >= 2, -17e3*(4 - y), -34e3 - 10e3*(2 - y))'
  []
  [sh] # K0 = 0.5
    type = ParsedFunction
    expression = '0.5*sv'
    symbol_names = 'sv'
    symbol_values = 'sv'
  []
  [weight] # vertical body force (N/m3): -gamma_unsat above the water table, -gamma' below
    type = ParsedFunction
    expression = 'if(y >= 2, -17e3, -10e3)'
  []
  [footing_uy]
    type = ParsedFunction
    expression = '-0.05*t'
  []
[]

[Kernels]
  [weight]
    type = BodyForce
    variable = disp_y
    function = weight
    extra_vector_tags = 'ref'
  []
[]

[BCs]
  [fix_x] # bottom, axis, right, rough footing
    type = DirichletBC
    variable = disp_x
    boundary = 'bottom left right footing'
    value = 0
  []
  [bottom_y]
    type = DirichletBC
    variable = disp_y
    boundary = bottom
    value = 0
  []
  [footing_y]
    type = FunctionDirichletBC
    variable = disp_y
    boundary = footing
    function = footing_uy
  []
[]

[UserObjects]
  [coh]
    type = SolidMechanicsHardeningConstant
    value = 1e3 # c' (Pa)
  []
  [phi]
    type = SolidMechanicsHardeningConstant
    value = 30 # phi' (deg)
    convert_to_radians = true
  []
  [psi]
    type = SolidMechanicsHardeningConstant
    value = 0 # psi (deg)
    convert_to_radians = true
  []
  [mc]
    type = SolidMechanicsPlasticMohrCoulomb
    cohesion = coh
    friction_angle = phi
    dilation_angle = psi
    mc_tip_smoother = 300 # Pa, < c cos(phi) = 866 Pa
    mc_edge_smoother = 25 # deg
    yield_function_tolerance = 1e-3 # Pa
    internal_constraint_tolerance = 1e-9
  []
  [tens]
    type = SolidMechanicsHardeningConstant
    value = 0.5e3 # tensile strength (Pa), assumption (see header)
  []
  [tc]
    type = SolidMechanicsPlasticTensile
    tensile_strength = tens
    tensile_tip_smoother = 100 # Pa, < T so that sigma = 0 is admissible
    yield_function_tolerance = 1e-3 # Pa
    internal_constraint_tolerance = 1e-9
  []
[]

[Materials]
  [elasticity]
    type = ComputeIsotropicElasticityTensor
    youngs_modulus = 13e6
    poissons_ratio = 0.3
  []
  [stress]
    type = ComputeMultiPlasticityStressInitial
    initial_stress = 'sh 0 0  0 sv 0  0 0 sh'
    plastic_models = 'mc tc'
    deactivation_scheme = optimized_to_safe_to_dumb # robust active-set search (2 surfaces)
    min_stepsize = 1e-3 # sub-stepping of the local return map (default 0.01)
    ep_plastic_tolerance = 1e-9
    tangent_operator = nonlinear
    max_NR_iterations = 100
    perform_finite_strain_rotations = false
  []
[]

[AuxVariables]
  [react_y]
    order = SECOND
  []
[]

[AuxKernels]
  [react_y]
    type = TagVectorAux
    variable = react_y
    v = disp_y
    vector_tag = ref
  []
[]

[Postprocessors]
  [settlement] # imposed footing displacement (m)
    type = FunctionValuePostprocessor
    function = footing_uy
  []
  [footing_force] # total vertical reaction on the footing (N), residual based
    type = NodalSum
    variable = react_y
    boundary = footing
  []
  [footing_force_sideset] # cross-check: integral of sigma_yy n_y over 'footing' (N)
    type = SidesetReaction
    direction = '0 1 0'
    stress_tensor = stress
    boundary = footing
  []
  [uy_corner] # settlement check at the top right corner (5, 4)
    type = PointValue
    variable = disp_y
    point = '5 4 0'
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
  petsc_options_iname = '-pc_type -pc_factor_mat_solver_package'
  petsc_options_value = 'lu       mumps'
  # Line search 'cp' (critical point secant) is needed with ComputeMultiPlasticityStress.
  line_search = cp
  nl_rel_tol = 1e-8
  nl_abs_tol = 1
  nl_max_its = 15 
  start_time = 0
  end_time = 1
  dtmin = 1e-5
  dtmax = 0.025
  [Predictor] # extrapolates the previous increment (monotonic loading)
    type = SimplePredictor
    scale = 1.0
  []
  [TimeStepper]
    type = IterationAdaptiveDT
    dt = 0.00625
    optimal_iterations = 10 
    iteration_window = 3
    growth_factor = 1.5
    cutback_factor = 0.5
  []
[]

[Outputs]
  exodus = true
  csv = true
[]
