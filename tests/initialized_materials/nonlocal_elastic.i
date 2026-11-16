# Affine loading, unloading, and reverse yielding on the original reference mesh.
[Mesh]
  type = GeneratedMesh
  dim = 3
  nx = 2
  ny = 1
  nz = 1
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
    type = ParsedFunction
    expression = 'if(x<0.5,min(0.8,0.2*t),0)'
  []
  [history]
    type = PiecewiseLinear
    x = '0 1 2 3 4 5 6'
    y = '0 .001 .002 .003 .0028 -.001 .002'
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
[UserObjects]
  [average_damage]
    type = RadialAverage
    prop_name = local_damage
    radius = .6
    weights = constant
    execute_on = 'INITIAL TIMESTEP_END'
  []
[]
[Materials]
  [nonlocal_damage]
    type = InitializedNonlocalDamage
    local_damage_model = damage
    average_UO = average_damage
    damage_index_name = nonlocal_damage
  []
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
    type = InitializedElasticStress
    base_name = effective
  []
  [nominal]
    type = RedbackDamageStress
    effective_base_name = effective
    damage_model = nonlocal_damage
  []
  [damage]
    type = InitializedScalarDamage
    damage_index_name = local_damage
    prescribed_damage = damage_driver
  []

[]
[AuxVariables]
  [local_damage]
    family = MONOMIAL
    order = CONSTANT
  []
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
[]
[AuxKernels]
  [local_damage]
    type = MaterialRealAux
    variable = local_damage
    property = local_damage
    execute_on = 'INITIAL TIMESTEP_END'
  []
  [damage_driver]
    type = FunctionAux
    variable = damage_driver
    function = damage_loading
    execute_on = 'INITIAL TIMESTEP_BEGIN'
  []
  [damage_index]
    type = MaterialRealAux
    variable = damage_index
    property = nonlocal_damage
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
[]
[Postprocessors]
  [local_damage_max]
    type = ElementExtremeValue
    variable = local_damage
    value_type = max
    execute_on = 'INITIAL TIMESTEP_END'
  []
  [local_damage_min]
    type = ElementExtremeValue
    variable = local_damage
    value_type = min
    execute_on = 'INITIAL TIMESTEP_END'
  []
  [nonlocal_damage_min]
    type = ElementExtremeValue
    variable = damage_index
    value_type = min
    execute_on = 'INITIAL TIMESTEP_END'
  []
  [nonlocal_damage_max]
    type = ElementExtremeValue
    variable = damage_index
    value_type = max
    execute_on = 'INITIAL TIMESTEP_END'
  []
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
[]
[Executioner]
  [Quadrature]
    order = FIRST
  []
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
