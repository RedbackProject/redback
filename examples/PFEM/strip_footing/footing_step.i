# One quasi-static PFEM step of the penetration of a rigid strip footing into an overconsolidated
# clay, in plane strain, run on the latest alpha-shape mesh. Half of the footing is modeled.
# The footing is not meshed: its base and side are boundaries of the background model. The
# footing pushes the clay through the displacement imposed on its base, which is rough.
#
# The clay is drained and follows the Modified Cam Clay model: elastic bulk modulus proportional
# to the mean stress, and a preconsolidation pressure that hardens exponentially with the plastic
# volumetric strain. Its initial state is set by run_strip_footing.py.
#
# The stress, plastic strain and plastic volumetric strain of the previous step are read from the
# CSV file of the 'state' user object (one row per old quadrature point). Each value is taken from
# the nearest row.
#
# run_strip_footing.py sets on the command line, at every step, Mesh/file, the file_base of each
# output, BCs/footing_y/function (the penetration increment), Executioner/start_time and
# end_time, the file name, nprop and nvoronoi of 'state' with the column_number of every
# <variable>_fcn, and the clay parameters that it also uses for the initial state.

[Mesh]
  type = FileMesh
  file = pfem.msh
[]

[GlobalParams]
  displacements = 'disp_x disp_y'
[]

[Physics]
  [SolidMechanics]
    [QuasiStatic]
      [all]
        strain = SMALL
        incremental = true
        add_variables = true
        # stress_zz is the out-of-plane stress
        generate_output = 'stress_xx stress_xy stress_yy stress_zz
                           plastic_strain_xx plastic_strain_xy plastic_strain_yy plastic_strain_zz'
        # Linear per element: least-squares fit of the quadrature point values, which keeps
        # their variation over the element instead of averaging it out at every remeshing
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
  [symmetry_x]
    type = DirichletBC
    variable = disp_x
    boundary = symmetry
    value = 0
  []
  [bottom_x]
    type = DirichletBC
    variable = disp_x
    boundary = bottom
    value = 0
  []
  [bottom_y]
    type = DirichletBC
    variable = disp_y
    boundary = bottom
    value = 0
  []
  [right_x]
    type = DirichletBC
    variable = disp_x
    boundary = right
    value = 0
  []
  # Rough footing base; frictionless footing side
  [footing_x]
    type = DirichletBC
    variable = disp_x
    boundary = 'footing_base footing_side'
    value = 0
  []
  # The driver sets the function: the penetration increment, applied linearly over the run
  [footing_y]
    type = FunctionDirichletBC
    variable = disp_y
    boundary = footing_base
  []
[]

[UserObjects]
  [state]
    type = PropertyReadFile
    read_type = voronoi
  []
  # pc = value_0 exp(-rate eps_vp), eps_vp < 0 in compaction; the driver sets value_0 and
  # rate = 1 / (lambda* - kappa*)
  [pc_law]
    type = SolidMechanicsHardeningExponential
    value_0 = -100e3
    value_residual = 0
    rate = 12.5
  []
  # Apparent cohesion of the overconsolidated crust: at zero mean stress, the clay at the free
  # surface resists q = M sqrt(ts |pc|), about 13 kPa, instead of nothing. Without it, the clay
  # against the footing side slides down past the footing corner within one Newton iteration
  [ts_law]
    type = SolidMechanicsHardeningConstant
    value = 5e3
  []
  [mcc]
    type = SolidMechanicsPlasticModifiedCamClay
    CSL = 1
    preconsolidation = pc_law
    tensile_strength = ts_law
    # The yield function is in Pa^2: 1 Pa^2 is an error of about 1e-5 Pa on stresses of order
    # 100 kPa
    yield_function_tolerance = 1
    internal_constraint_tolerance = 1e-10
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
  [eps_vp_fcn]
    type = PiecewiseConstantFromCSV
    read_prop_user_object = state
    read_type = voronoi
  []
[]

# Plastic volumetric strain, the internal parameter of the Modified Cam Clay model
[AuxVariables]
  [eps_vp]
    order = FIRST
    family = MONOMIAL
  []
[]

[AuxKernels]
  [eps_vp]
    type = MaterialStdVectorAux
    property = plastic_internal_parameter
    index = 0
    variable = eps_vp
  []
[]

[Materials]
  # Bulk modulus -p / kappa*, from the stress at the beginning of the time step; the driver sets
  # kappa*
  [elasticity]
    type = ComputeCamClayElasticityTensor
    kappa_star = 0.02
    poissons_ratio = 0.3
    # Stiffness of the clay at the free surface, where the mean stress vanishes: E = 0.6 MPa
    min_pressure = 10e3
  []
  [stress]
    type = ComputeMultiPlasticityStressInitial
    plastic_models = mcc
    ep_plastic_tolerance = 1e-10
    max_NR_iterations = 50
    min_stepsize = 1e-4
    tangent_operator = nonlinear
    perform_finite_strain_rotations = false
    # Components ordered xx yx zx xy yy zy xz yz zz
    initial_stress = 'stress_xx_fcn stress_xy_fcn 0
                      stress_xy_fcn stress_yy_fcn 0
                      0             0             stress_zz_fcn'
    initial_plastic_strain = 'plastic_strain_xx_fcn plastic_strain_xy_fcn 0
                              plastic_strain_xy_fcn plastic_strain_yy_fcn 0
                              0                     0                     plastic_strain_zz_fcn'
    initial_internal = eps_vp_fcn
  []
  [density]
    type = GenericConstantMaterial
    prop_names = density
    prop_values = 1800
  []
[]

[Postprocessors]
  # Force of the clay on the half footing, per unit length (N/m)
  [footing_force]
    type = SidesetReaction
    boundary = footing_base
    stress_tensor = stress
    direction = '0 -1 0'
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
  # start_time and end_time, one PFEM step apart, are set by the driver. The time step is cut
  # back when Newton fails, which happens when the clay at the footing corners yields, and grows
  # back when it converges easily
  [TimeStepper]
    type = IterationAdaptiveDT
    dt = 0.25
    optimal_iterations = 6
    growth_factor = 2
    cutback_factor = 0.5
  []
  nl_abs_tol = 1e-6
  nl_rel_tol = 1e-10
  nl_max_its = 30
  petsc_options_iname = '-pc_type -pc_factor_mat_solver_type'
  petsc_options_value = 'lu       mumps'
[]

# State transferred to the next mesh: one row per quadrature point and one row per node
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
                plastic_strain_xx plastic_strain_xy plastic_strain_yy plastic_strain_zz eps_vp'
    discontinuous = true
    sort_by = x
    execute_on = timestep_end
  []
  [nodes]
    type = NodalValueSampler
    variable = 'disp_x disp_y'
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
