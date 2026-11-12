# Shear strength reduction with SolidMechanicsHardeningTime on a single element.
# The strain is held constant, eps = (1.5e-3, -1e-3, -4e-3), and the Mohr-Coulomb cohesion and
# friction angle are reduced by F = 1 + t. The stress stays on the reduced yield surface: 'f' is
# the Mohr-Coulomb yield function evaluated with c0/F and atan(tan(phi0)/F), and must be zero.

c0 = 10e3 # Pa
phi0 = 30 # deg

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
    generate_output = 'max_principal_stress mid_principal_stress min_principal_stress'
  []
[]

[BCs]
  [x]
    type = FunctionDirichletBC
    variable = disp_x
    boundary = 'left right bottom top back front'
    function = '1.5e-3*x'
  []
  [y]
    type = FunctionDirichletBC
    variable = disp_y
    boundary = 'left right bottom top back front'
    function = '-1e-3*y'
  []
  [z]
    type = FunctionDirichletBC
    variable = disp_z
    boundary = 'left right bottom top back front'
    function = '-4e-3*z'
  []
[]

[UserObjects]
  [coh]
    type = SolidMechanicsHardeningTime
    value = ${c0}
  []
  [phi]
    type = SolidMechanicsHardeningTime
    value = ${phi0}
    convert_to_radians = true
    reduce_tangent = true
  []
  [psi]
    type = SolidMechanicsHardeningConstant
    value = 0
  []
  [mc]
    type = SolidMechanicsPlasticMohrCoulomb
    cohesion = coh
    friction_angle = phi
    dilation_angle = psi
    mc_tip_smoother = 0
    mc_edge_smoother = 25 # deg; the stress state stays away from the edges
    yield_function_tolerance = 1e-6 # Pa
    internal_constraint_tolerance = 1e-10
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
    plastic_models = mc
    ep_plastic_tolerance = 1e-10
    perform_finite_strain_rotations = false
  []
[]

[Postprocessors]
  [s_max]
    type = ElementAverageValue
    variable = max_principal_stress
  []
  [s_mid]
    type = ElementAverageValue
    variable = mid_principal_stress
  []
  [s_min]
    type = ElementAverageValue
    variable = min_principal_stress
  []
  [phi_r] # reduced friction angle (rad)
    type = ParsedPostprocessor
    use_t = true
    expression = 'atan(${fparse tan(phi0*pi/180)}/(1 + t))'
  []
  [f] # yield function with the reduced parameters (Pa)
    type = ParsedPostprocessor
    pp_names = 's_max s_min phi_r'
    use_t = true
    expression = '0.5*(s_max - s_min) + 0.5*(s_max + s_min)*sin(phi_r) - ${c0}/(1 + t)*cos(phi_r)'
  []
[]

[Executioner]
  type = Transient
  solve_type = NEWTON
  dt = 0.25
  end_time = 3
[]

[Outputs]
  csv = true
[]
