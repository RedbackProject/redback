# Evolution of a tensile strength with SolidMechanicsHardeningLinear.
# A single element is stretched by 2.5e-4*t in the z direction with a weak-plane tensile
# model, so that stress_zz is the tensile strength. 'strength' is the linear softening law
# evaluated at the internal parameter 'intnl', and 'error' = stress_zz - strength must be zero
# once the element yields (stress_zz = 10e3 Pa, from t = 3.33).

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
    generate_output = 'stress_zz'
  []
[]

[BCs]
  [x]
    type = DirichletBC
    variable = disp_x
    boundary = 'back front'
    value = 0
  []
  [y]
    type = DirichletBC
    variable = disp_y
    boundary = 'back front'
    value = 0
  []
  [z_back]
    type = DirichletBC
    variable = disp_z
    boundary = back
    value = 0
  []
  [z_front]
    type = FunctionDirichletBC
    variable = disp_z
    boundary = front
    function = '2.5e-4*t'
  []
[]

[AuxVariables]
  [intnl]
    order = CONSTANT
    family = MONOMIAL
  []
[]

[AuxKernels]
  [intnl]
    type = MaterialStdVectorAux
    property = plastic_internal_parameter
    index = 0
    variable = intnl
  []
[]

[UserObjects]
  [str]
    type = SolidMechanicsHardeningLinear
    value_0 = 10e3 # Pa
    value_residual = 2e3 # Pa
    internal_0 = 0.5e-3
    # the softening slope, -4e6 Pa, is smaller than the uniaxial strain modulus 12e6 Pa, so that
    # the return map has a unique solution
    internal_limit = 2.5e-3
  []
  [wpt]
    type = SolidMechanicsPlasticWeakPlaneTensile
    tensile_strength = str
    yield_function_tolerance = 1e-6 # Pa
    internal_constraint_tolerance = 1e-11
  []
[]

[Materials]
  [elasticity]
    type = ComputeIsotropicElasticityTensor
    youngs_modulus = 10e6
    poissons_ratio = 0.25
  []
  [stress]
    type = ComputeMultiPlasticityStress
    plastic_models = wpt
    transverse_direction = '0 0 1'
    ep_plastic_tolerance = 1e-11
    perform_finite_strain_rotations = false
  []
[]

[Postprocessors]
  [intnl]
    type = ElementAverageValue
    variable = intnl
  []
  [s_zz]
    type = ElementAverageValue
    variable = stress_zz
  []
  [strength]
    type = ParsedPostprocessor
    pp_names = 'intnl'
    expression = 'if(intnl <= 0.5e-3, 10e3, if(intnl >= 2.5e-3, 2e3, 10e3 - 4e6*(intnl - 0.5e-3)))'
  []
  [error]
    type = ParsedPostprocessor
    pp_names = 's_zz strength'
    expression = 's_zz - strength'
  []
[]

[Executioner]
  type = Transient
  solve_type = NEWTON
  dt = 1
  end_time = 16
[]

[Outputs]
  csv = true
[]
