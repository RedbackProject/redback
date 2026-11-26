# One dynamic PFEM step of the soil column collapse, run on the latest alpha-shape mesh.
# The column collapses under gravity.
#
# The stress, strains and internal parameter of the previous step are read from the CSV file of
# the 'state' user object (one row per old quadrature point) and the velocities and accelerations from
# the one of 'kinematics' (one row per old node). Each value is taken from the nearest row.
#
# run_column_collapse.py sets on the command line, at every step, the parameters that depend on
# the previous mesh: the file name, nprop and nvoronoi of both user objects, the column_number of
# every <variable>_fcn function, Executioner/start_time and end_time, Mesh/file and the file_base
# of each output.

[Mesh]
  type = FileMesh
  file = pfem.msh
[]

[GlobalParams]
  displacements = 'disp_x disp_y'
[]

[Physics]
  [SolidMechanics]
    [Dynamic]
      [all]
        strain = SMALL
        incremental = true
        add_variables = true
        newmark_beta = 0.25
        newmark_gamma = 0.5
        generate_output = 'stress_xx stress_xy stress_yy stress_zz
                           elastic_strain_xx elastic_strain_xy elastic_strain_yy elastic_strain_zz
                           plastic_strain_xx plastic_strain_xy plastic_strain_yy plastic_strain_zz'
        material_output_order = FIRST
      []
    []
  []
[]

[Kernels]
  [gravity_y]
    type = Gravity
    variable = disp_y
    value = -9.81
  []
[]

[BCs]
  # Frictionless base, so that the particles reaching the ground keep sliding on it
  [bottom_y]
    type = DirichletBC
    variable = disp_y
    boundary = bottom
    value = 0
  []
  # Half of the column is modeled
  [symmetry_x]
    type = DirichletBC
    variable = disp_x
    boundary = symmetry
    value = 0
  []
[]

[UserObjects]
  [state]
    type = PropertyReadFile
    read_type = voronoi
  []
  [kinematics]
    type = PropertyReadFile
    read_type = voronoi
  []
  [mc_coh]
    type = SolidMechanicsHardeningConstant
    value = 1500
  []
  [mc_phi]
    type = SolidMechanicsHardeningConstant
    value = 0
  []
  [mc_psi]
    type = SolidMechanicsHardeningConstant
    value = 0
  []
  [mc]
    type = SolidMechanicsPlasticMohrCoulomb
    cohesion = mc_coh
    friction_angle = mc_phi
    dilation_angle = mc_psi
    mc_tip_smoother = 0
    mc_edge_smoother = 25
    yield_function_tolerance = 1e-3
    internal_constraint_tolerance = 1e-8
  []
[]

[Functions]
  [stress_xx_fcn]
    type = PiecewiseConstantFromCSV
    read_prop_user_object = state
    read_type = voronoi
  []
  [stress_xy_fcn]
    type = PiecewiseConstantFromCSV
    read_prop_user_object = state
    read_type = voronoi
  []
  [stress_yy_fcn]
    type = PiecewiseConstantFromCSV
    read_prop_user_object = state
    read_type = voronoi
  []
  [stress_zz_fcn]
    type = PiecewiseConstantFromCSV
    read_prop_user_object = state
    read_type = voronoi
  []
  [elastic_strain_xx_fcn]
    type = PiecewiseConstantFromCSV
    read_prop_user_object = state
    read_type = voronoi
  []
  [elastic_strain_xy_fcn]
    type = PiecewiseConstantFromCSV
    read_prop_user_object = state
    read_type = voronoi
  []
  [elastic_strain_yy_fcn]
    type = PiecewiseConstantFromCSV
    read_prop_user_object = state
    read_type = voronoi
  []
  [elastic_strain_zz_fcn]
    type = PiecewiseConstantFromCSV
    read_prop_user_object = state
    read_type = voronoi
  []
  [plastic_strain_xx_fcn]
    type = PiecewiseConstantFromCSV
    read_prop_user_object = state
    read_type = voronoi
  []
  [plastic_strain_xy_fcn]
    type = PiecewiseConstantFromCSV
    read_prop_user_object = state
    read_type = voronoi
  []
  [plastic_strain_yy_fcn]
    type = PiecewiseConstantFromCSV
    read_prop_user_object = state
    read_type = voronoi
  []
  [plastic_strain_zz_fcn]
    type = PiecewiseConstantFromCSV
    read_prop_user_object = state
    read_type = voronoi
  []
  [mc_int_fcn]
    type = PiecewiseConstantFromCSV
    read_prop_user_object = state
    read_type = voronoi
  []
  [vel_x_fcn]
    type = PiecewiseConstantFromCSV
    read_prop_user_object = kinematics
    read_type = voronoi
  []
  [vel_y_fcn]
    type = PiecewiseConstantFromCSV
    read_prop_user_object = kinematics
    read_type = voronoi
  []
  [accel_x_fcn]
    type = PiecewiseConstantFromCSV
    read_prop_user_object = kinematics
    read_type = voronoi
  []
  [accel_y_fcn]
    type = PiecewiseConstantFromCSV
    read_prop_user_object = kinematics
    read_type = voronoi
  []
[]

[ICs]
  [vel_x]
    type = FunctionIC
    variable = vel_x
    function = vel_x_fcn
  []
  [vel_y]
    type = FunctionIC
    variable = vel_y
    function = vel_y_fcn
  []
  [accel_x]
    type = FunctionIC
    variable = accel_x
    function = accel_x_fcn
  []
  [accel_y]
    type = FunctionIC
    variable = accel_y
    function = accel_y_fcn
  []
[]

[AuxVariables]
  [mc_int]
    order = FIRST
    family = MONOMIAL
  []
[]

[AuxKernels]
  [mc_int]
    type = MaterialStdVectorAux
    property = plastic_internal_parameter
    index = 0
    variable = mc_int
  []
[]

[Materials]
  [elasticity_tensor]
    type = ComputeIsotropicElasticityTensor
    youngs_modulus = 1e6
    poissons_ratio = 0.4
  []
  [stress]
    type = ComputeMultiPlasticityStressInitial
    plastic_models = mc
    ep_plastic_tolerance = 1e-9
    perform_finite_strain_rotations = false
    min_stepsize = 0.01
    # Components ordered xx yx zx xy yy zy xz yz zz
    initial_stress = 'stress_xx_fcn stress_xy_fcn 0
                      stress_xy_fcn stress_yy_fcn 0
                      0             0             stress_zz_fcn'
    initial_elastic_strain = 'elastic_strain_xx_fcn elastic_strain_xy_fcn 0
                              elastic_strain_xy_fcn elastic_strain_yy_fcn 0
                              0                     0                     elastic_strain_zz_fcn'
    initial_plastic_strain = 'plastic_strain_xx_fcn plastic_strain_xy_fcn 0
                              plastic_strain_xy_fcn plastic_strain_yy_fcn 0
                              0                     0                     plastic_strain_zz_fcn'
    initial_internal = mc_int_fcn
  []
  [density]
    type = GenericConstantMaterial
    prop_names = density
    prop_values = 1800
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
  # start_time and end_time, one PFEM step apart, are set by the driver
  dt = 0.005
  line_search = basic
  automatic_scaling = true
  nl_abs_tol = 1e-7
  nl_max_its = 20
  petsc_options_iname = '-pc_type -pc_factor_mat_solver_type'
  petsc_options_value = 'lu       mumps'
[]

# State transferred to the next mesh, as in column_init.i
[Positions]
  [qp_locations]
    type = QuadraturePointsPositions
    # Same rule as the solver default for linear elements (4 points per triangle)
    quadrature_order = THIRD
    # Without a block restriction, QuadraturePointsPositions also returns one spurious point
    # at the origin per element
    block = pfem_volume
  []
[]

[VectorPostprocessors]
  [quadrature_points]
    type = PositionsFunctorValueSampler
    positions = qp_locations
    functors = 'disp_x disp_y
                stress_xx stress_xy stress_yy stress_zz
                elastic_strain_xx elastic_strain_xy elastic_strain_yy elastic_strain_zz
                plastic_strain_xx plastic_strain_xy plastic_strain_yy plastic_strain_zz mc_int'
    discontinuous = true
    sort_by = x
    execute_on = timestep_end
  []
  [nodes]
    type = NodalValueSampler
    variable = 'disp_x disp_y vel_x vel_y accel_x accel_y'
    sort_by = id
    execute_on = timestep_end
  []
[]

[Outputs]
  # Final configuration of the step, i.e. the particle positions for the next mesh
  [exodus]
    type = Exodus
    use_displaced = true
    execute_on = final
  []
  # Samples of the end of the run only, in <file_base>_<sampler>_FINAL.csv
  [csv]
    type = CSV
    execute_on = final
    create_final_symlink = true
  []
[]
