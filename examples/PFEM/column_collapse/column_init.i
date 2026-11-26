# Initial PFEM step: quasi-static gravity loading of the soil column.
# The cohesion is high enough for the column to stay elastic, so this step only sets up the
# geostatic stress transferred to the dynamic steps (column_step.i).
#
# Run by run_column_collapse.py, which sets Mesh/file and the file_base of each output on the
# command line.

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
        generate_output = 'stress_xx stress_xy stress_yy stress_zz
                           elastic_strain_xx elastic_strain_xy elastic_strain_yy elastic_strain_zz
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

[UserObjects]
  [mc_coh]
    type = SolidMechanicsHardeningConstant
    value = 50e3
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

[Materials]
  [elasticity_tensor]
    type = ComputeIsotropicElasticityTensor
    youngs_modulus = 1e6
    poissons_ratio = 0.4
  []
  [stress]
    type = ComputeMultiPlasticityStress
    plastic_models = mc
    ep_plastic_tolerance = 1e-9
    perform_finite_strain_rotations = false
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
  end_time = 1
  dt = 1
  nl_abs_tol = 1e-7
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
                elastic_strain_xx elastic_strain_xy elastic_strain_yy elastic_strain_zz
                plastic_strain_xx plastic_strain_xy plastic_strain_yy plastic_strain_zz mc_int'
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
