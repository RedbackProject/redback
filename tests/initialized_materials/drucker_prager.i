# Affine loading, unloading, and reverse yielding on the original reference mesh.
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
[Variables]
  [disp_x]
  []
  [disp_y]
  []
  [disp_z]
  []
[]
[Functions]
  [damage_loading]
    type = PiecewiseLinear
    x = '0 1 2 3 4 5 6'
    y = '0 .1 .25 .4 .2 .6 .7'
  []
  [history]
    type = PiecewiseLinear
    x = '0 1 2 3 4 5 6'
    y = '0 -.001 -.002 -.003 -.0028 -.0025 -.004'
  []
  [loading]
    type = ParsedFunction
    expression = 'h*(x+0.4*y)'
    symbol_names = h
    symbol_values = history
  []
  [initial_x]
    type = ParsedFunction
    expression = '0'
  []
[]
[ICs]
  [ux]
    type = FunctionIC
    variable = disp_x
    function = initial_x
  []
[]
[Kernels]
  [ux]
    type = StressDivergenceTensors
    variable = disp_x
    component = 0
  []
  [uy]
    type = StressDivergenceTensors
    variable = disp_y
    component = 1
  []
  [uz]
    type = StressDivergenceTensors
    variable = disp_z
    component = 2
  []
[]
[BCs]
  [ux]
    type = FunctionDirichletBC
    variable = disp_x
    boundary = 'left right bottom top back front'
    function = loading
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
[Materials]
  [strain]
    type = InitializedIncrementalStrain
    base_name = effective
  []
  [elasticity]
    type = ComputeIsotropicElasticityTensor
    base_name = effective
    youngs_modulus = 640
    poissons_ratio = .35
  []
  [stress]
    type = InitializedMultiPlasticityStress
    base_name = effective
    plastic_models = dp
    ep_plastic_tolerance = 1e-12
  []
  [nominal]
    type = RedbackDamageStress
    effective_base_name = effective
    damage_model = damage
  []
  [damage]
    type = InitializedScalarDamage
    prescribed_damage = damage_driver
  []

[]
[UserObjects]
  [cohesion]
    type = SolidMechanicsHardeningExponential
    value_0 = .1
    value_residual = .15
    rate = 100
  []
  [friction]
    type = SolidMechanicsHardeningConstant
    value = 20
    convert_to_radians = true
  []
  [dilation]
    type = SolidMechanicsHardeningConstant
    value = 5
    convert_to_radians = true
  []
  [dp]
    type = SolidMechanicsPlasticDruckerPrager
    mc_cohesion = cohesion
    mc_friction_angle = friction
    mc_dilation_angle = dilation
    yield_function_tolerance = 1e-10
    internal_constraint_tolerance = 1e-12
  []
[]
[AuxVariables]
  [damage_driver]
    family = MONOMIAL
    order = CONSTANT
  []
  [damage_index]
    family = MONOMIAL
    order = CONSTANT
  []
  [nominal_xx]
    family = MONOMIAL
    order = CONSTANT
  []
  [stress_00]
    family = MONOMIAL
    order = CONSTANT
  []
  [stress_11]
    family = MONOMIAL
    order = CONSTANT
  []
  [stress_22]
    family = MONOMIAL
    order = CONSTANT
  []
  [stress_01]
    family = MONOMIAL
    order = CONSTANT
  []
  [stress_02]
    family = MONOMIAL
    order = CONSTANT
  []
  [stress_12]
    family = MONOMIAL
    order = CONSTANT
  []
  [elastic_strain_00]
    family = MONOMIAL
    order = CONSTANT
  []
  [elastic_strain_11]
    family = MONOMIAL
    order = CONSTANT
  []
  [elastic_strain_22]
    family = MONOMIAL
    order = CONSTANT
  []
  [elastic_strain_01]
    family = MONOMIAL
    order = CONSTANT
  []
  [elastic_strain_02]
    family = MONOMIAL
    order = CONSTANT
  []
  [elastic_strain_12]
    family = MONOMIAL
    order = CONSTANT
  []
  [plastic_strain_00]
    family = MONOMIAL
    order = CONSTANT
  []
  [plastic_strain_11]
    family = MONOMIAL
    order = CONSTANT
  []
  [plastic_strain_22]
    family = MONOMIAL
    order = CONSTANT
  []
  [plastic_strain_01]
    family = MONOMIAL
    order = CONSTANT
  []
  [plastic_strain_02]
    family = MONOMIAL
    order = CONSTANT
  []
  [plastic_strain_12]
    family = MONOMIAL
    order = CONSTANT
  []
  [total_strain_00]
    family = MONOMIAL
    order = CONSTANT
  []
  [total_strain_11]
    family = MONOMIAL
    order = CONSTANT
  []
  [total_strain_22]
    family = MONOMIAL
    order = CONSTANT
  []
  [total_strain_01]
    family = MONOMIAL
    order = CONSTANT
  []
  [total_strain_02]
    family = MONOMIAL
    order = CONSTANT
  []
  [total_strain_12]
    family = MONOMIAL
    order = CONSTANT
  []
  [eqv]
    family = MONOMIAL
    order = CONSTANT
  []
[]
[AuxKernels]
  [damage_driver]
    type = FunctionAux
    variable = damage_driver
    function = damage_loading
    execute_on = 'INITIAL TIMESTEP_BEGIN'
  []
  [damage_index]
    type = MaterialRealAux
    variable = damage_index
    property = damage_index
    execute_on = 'INITIAL TIMESTEP_END'
  []
  [nominal_xx]
    type = RankTwoAux
    variable = nominal_xx
    rank_two_tensor = stress
    index_i = 0
    index_j = 0
    execute_on = 'INITIAL TIMESTEP_END'
  []
  [stress_00]
    type = RankTwoAux
    variable = stress_00
    rank_two_tensor = effective_stress
    index_i = 0
    index_j = 0
    execute_on = 'INITIAL TIMESTEP_END'
  []
  [stress_11]
    type = RankTwoAux
    variable = stress_11
    rank_two_tensor = effective_stress
    index_i = 1
    index_j = 1
    execute_on = 'INITIAL TIMESTEP_END'
  []
  [stress_22]
    type = RankTwoAux
    variable = stress_22
    rank_two_tensor = effective_stress
    index_i = 2
    index_j = 2
    execute_on = 'INITIAL TIMESTEP_END'
  []
  [stress_01]
    type = RankTwoAux
    variable = stress_01
    rank_two_tensor = effective_stress
    index_i = 0
    index_j = 1
    execute_on = 'INITIAL TIMESTEP_END'
  []
  [stress_02]
    type = RankTwoAux
    variable = stress_02
    rank_two_tensor = effective_stress
    index_i = 0
    index_j = 2
    execute_on = 'INITIAL TIMESTEP_END'
  []
  [stress_12]
    type = RankTwoAux
    variable = stress_12
    rank_two_tensor = effective_stress
    index_i = 1
    index_j = 2
    execute_on = 'INITIAL TIMESTEP_END'
  []
  [elastic_strain_00]
    type = RankTwoAux
    variable = elastic_strain_00
    rank_two_tensor = effective_elastic_strain
    index_i = 0
    index_j = 0
    execute_on = 'INITIAL TIMESTEP_END'
  []
  [elastic_strain_11]
    type = RankTwoAux
    variable = elastic_strain_11
    rank_two_tensor = effective_elastic_strain
    index_i = 1
    index_j = 1
    execute_on = 'INITIAL TIMESTEP_END'
  []
  [elastic_strain_22]
    type = RankTwoAux
    variable = elastic_strain_22
    rank_two_tensor = effective_elastic_strain
    index_i = 2
    index_j = 2
    execute_on = 'INITIAL TIMESTEP_END'
  []
  [elastic_strain_01]
    type = RankTwoAux
    variable = elastic_strain_01
    rank_two_tensor = effective_elastic_strain
    index_i = 0
    index_j = 1
    execute_on = 'INITIAL TIMESTEP_END'
  []
  [elastic_strain_02]
    type = RankTwoAux
    variable = elastic_strain_02
    rank_two_tensor = effective_elastic_strain
    index_i = 0
    index_j = 2
    execute_on = 'INITIAL TIMESTEP_END'
  []
  [elastic_strain_12]
    type = RankTwoAux
    variable = elastic_strain_12
    rank_two_tensor = effective_elastic_strain
    index_i = 1
    index_j = 2
    execute_on = 'INITIAL TIMESTEP_END'
  []
  [plastic_strain_00]
    type = RankTwoAux
    variable = plastic_strain_00
    rank_two_tensor = plastic_strain
    index_i = 0
    index_j = 0
    execute_on = 'INITIAL TIMESTEP_END'
  []
  [plastic_strain_11]
    type = RankTwoAux
    variable = plastic_strain_11
    rank_two_tensor = plastic_strain
    index_i = 1
    index_j = 1
    execute_on = 'INITIAL TIMESTEP_END'
  []
  [plastic_strain_22]
    type = RankTwoAux
    variable = plastic_strain_22
    rank_two_tensor = plastic_strain
    index_i = 2
    index_j = 2
    execute_on = 'INITIAL TIMESTEP_END'
  []
  [plastic_strain_01]
    type = RankTwoAux
    variable = plastic_strain_01
    rank_two_tensor = plastic_strain
    index_i = 0
    index_j = 1
    execute_on = 'INITIAL TIMESTEP_END'
  []
  [plastic_strain_02]
    type = RankTwoAux
    variable = plastic_strain_02
    rank_two_tensor = plastic_strain
    index_i = 0
    index_j = 2
    execute_on = 'INITIAL TIMESTEP_END'
  []
  [plastic_strain_12]
    type = RankTwoAux
    variable = plastic_strain_12
    rank_two_tensor = plastic_strain
    index_i = 1
    index_j = 2
    execute_on = 'INITIAL TIMESTEP_END'
  []
  [total_strain_00]
    type = RankTwoAux
    variable = total_strain_00
    rank_two_tensor = effective_total_strain
    index_i = 0
    index_j = 0
    execute_on = 'INITIAL TIMESTEP_END'
  []
  [total_strain_11]
    type = RankTwoAux
    variable = total_strain_11
    rank_two_tensor = effective_total_strain
    index_i = 1
    index_j = 1
    execute_on = 'INITIAL TIMESTEP_END'
  []
  [total_strain_22]
    type = RankTwoAux
    variable = total_strain_22
    rank_two_tensor = effective_total_strain
    index_i = 2
    index_j = 2
    execute_on = 'INITIAL TIMESTEP_END'
  []
  [total_strain_01]
    type = RankTwoAux
    variable = total_strain_01
    rank_two_tensor = effective_total_strain
    index_i = 0
    index_j = 1
    execute_on = 'INITIAL TIMESTEP_END'
  []
  [total_strain_02]
    type = RankTwoAux
    variable = total_strain_02
    rank_two_tensor = effective_total_strain
    index_i = 0
    index_j = 2
    execute_on = 'INITIAL TIMESTEP_END'
  []
  [total_strain_12]
    type = RankTwoAux
    variable = total_strain_12
    rank_two_tensor = effective_total_strain
    index_i = 1
    index_j = 2
    execute_on = 'INITIAL TIMESTEP_END'
  []
  [eqv]
    type = MaterialStdVectorAux
    variable = eqv
    property = plastic_internal_parameter
    index = 0
    execute_on = 'INITIAL TIMESTEP_END'
  []
[]
[Postprocessors]
  [damage_index]
    type = ElementAverageValue
    variable = damage_index
    execute_on = 'INITIAL TIMESTEP_END'
  []
  [nominal_xx]
    type = ElementAverageValue
    variable = nominal_xx
    execute_on = 'INITIAL TIMESTEP_END'
  []
  [stress_00]
    type = ElementAverageValue
    variable = stress_00
    execute_on = 'INITIAL TIMESTEP_END'
  []
  [stress_11]
    type = ElementAverageValue
    variable = stress_11
    execute_on = 'INITIAL TIMESTEP_END'
  []
  [stress_22]
    type = ElementAverageValue
    variable = stress_22
    execute_on = 'INITIAL TIMESTEP_END'
  []
  [stress_01]
    type = ElementAverageValue
    variable = stress_01
    execute_on = 'INITIAL TIMESTEP_END'
  []
  [stress_02]
    type = ElementAverageValue
    variable = stress_02
    execute_on = 'INITIAL TIMESTEP_END'
  []
  [stress_12]
    type = ElementAverageValue
    variable = stress_12
    execute_on = 'INITIAL TIMESTEP_END'
  []
  [elastic_strain_00]
    type = ElementAverageValue
    variable = elastic_strain_00
    execute_on = 'INITIAL TIMESTEP_END'
  []
  [elastic_strain_11]
    type = ElementAverageValue
    variable = elastic_strain_11
    execute_on = 'INITIAL TIMESTEP_END'
  []
  [elastic_strain_22]
    type = ElementAverageValue
    variable = elastic_strain_22
    execute_on = 'INITIAL TIMESTEP_END'
  []
  [elastic_strain_01]
    type = ElementAverageValue
    variable = elastic_strain_01
    execute_on = 'INITIAL TIMESTEP_END'
  []
  [elastic_strain_02]
    type = ElementAverageValue
    variable = elastic_strain_02
    execute_on = 'INITIAL TIMESTEP_END'
  []
  [elastic_strain_12]
    type = ElementAverageValue
    variable = elastic_strain_12
    execute_on = 'INITIAL TIMESTEP_END'
  []
  [plastic_strain_00]
    type = ElementAverageValue
    variable = plastic_strain_00
    execute_on = 'INITIAL TIMESTEP_END'
  []
  [plastic_strain_11]
    type = ElementAverageValue
    variable = plastic_strain_11
    execute_on = 'INITIAL TIMESTEP_END'
  []
  [plastic_strain_22]
    type = ElementAverageValue
    variable = plastic_strain_22
    execute_on = 'INITIAL TIMESTEP_END'
  []
  [plastic_strain_01]
    type = ElementAverageValue
    variable = plastic_strain_01
    execute_on = 'INITIAL TIMESTEP_END'
  []
  [plastic_strain_02]
    type = ElementAverageValue
    variable = plastic_strain_02
    execute_on = 'INITIAL TIMESTEP_END'
  []
  [plastic_strain_12]
    type = ElementAverageValue
    variable = plastic_strain_12
    execute_on = 'INITIAL TIMESTEP_END'
  []
  [total_strain_00]
    type = ElementAverageValue
    variable = total_strain_00
    execute_on = 'INITIAL TIMESTEP_END'
  []
  [total_strain_11]
    type = ElementAverageValue
    variable = total_strain_11
    execute_on = 'INITIAL TIMESTEP_END'
  []
  [total_strain_22]
    type = ElementAverageValue
    variable = total_strain_22
    execute_on = 'INITIAL TIMESTEP_END'
  []
  [total_strain_01]
    type = ElementAverageValue
    variable = total_strain_01
    execute_on = 'INITIAL TIMESTEP_END'
  []
  [total_strain_02]
    type = ElementAverageValue
    variable = total_strain_02
    execute_on = 'INITIAL TIMESTEP_END'
  []
  [total_strain_12]
    type = ElementAverageValue
    variable = total_strain_12
    execute_on = 'INITIAL TIMESTEP_END'
  []
  [eqv]
    type = ElementAverageValue
    variable = eqv
    execute_on = 'INITIAL TIMESTEP_END'
  []
[]
[Executioner]
  type = Transient
  solve_type = NEWTON
  dt = .25
  end_time = 6
  nl_abs_tol = 1e-11
  nl_rel_tol = 1e-11
  petsc_options_iname = '-pc_type'
  petsc_options_value = 'lu'
[]
[Outputs]
  csv = true
  execute_on = 'INITIAL TIMESTEP_END'
[]
