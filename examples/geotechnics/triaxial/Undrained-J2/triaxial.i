# Undrained triaxial test on one element, TOTAL stress J2 (von Mises) perfect plasticity
# (ComputeMultiPlasticityStress), i.e. the PLAXIS "Undrained C" approach.

p0 = 100e3 # initial isotropic TOTAL stress = cell pressure (Pa, compression positive)
K = 0 # stress path parameter d(sigma_r)/d(sigma_a)
eps_max = -0.05 # final axial strain (< 0 compression, > 0 extension)
n_steps = 200

c_eff = 1e3 # Pa
phi_eff = 30 # deg
E_eff = 13e6 # Pa
nu_eff = 0.3
p0_eff = 100e3 # isotropic effective consolidation stress p'0 (Pa); fixes su, NOT changed with p0
nu_u = 0.495
su = ${fparse 3 * (c_eff * cos(phi_eff * pi / 180) + p0_eff * sin(phi_eff * pi / 180)) / (3 - sin(phi_eff * pi / 180))} # 61.04 kPa
E_u = ${fparse E_eff / (1 + nu_eff) * (1 + nu_u)} # 2 G (1 + nu_u) = 14.95 MPa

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
    eigenstrain_names = ini_stress
    generate_output = 'stress_xx stress_yy stress_zz strain_xx strain_yy strain_zz'
  []
[]

[Functions]
  [axial_disp]
    type = ParsedFunction
    expression = 'eps_max * t'
    symbol_names = eps_max
    symbol_values = ${eps_max}
  []
  [lateral_pressure] # sigma_r (Pa, compression positive); p0 until sigma_a is available
    type = ParsedFunction
    expression = 'if(sa > 0, p0 + K * (sa - p0), p0)'
    symbol_names = 'sa p0 K'
    symbol_values = 'sigma_a ${p0} ${K}'
  []
[]

[BCs]
  [x0]
    type = DirichletBC
    variable = disp_x
    boundary = left
    value = 0
  []
  [y0]
    type = DirichletBC
    variable = disp_y
    boundary = bottom
    value = 0
  []
  [z0]
    type = DirichletBC
    variable = disp_z
    boundary = back
    value = 0
  []
  [axial]
    type = FunctionDirichletBC
    variable = disp_z
    boundary = front
    function = axial_disp
  []
  [Pressure]
    [lateral]
      boundary = 'right top'
      function = lateral_pressure
      use_displaced_mesh = false # small strain: pressure = stress on the reference face
    []
  []
[]

[UserObjects]
  [sy] # sigma_y = 2 su (triaxial match, see header)
    type = SolidMechanicsHardeningConstant
    value = ${fparse 2 * su}
  []
  [j2]
    type = SolidMechanicsPlasticJ2
    yield_strength = sy
    yield_function_tolerance = 1e-3 # Pa
    internal_constraint_tolerance = 1e-9
  []
[]

[Materials]
  [elasticity] # undrained: same G as the drained sand, nu_u = 0.495
    type = ComputeIsotropicElasticityTensor
    youngs_modulus = ${E_u}
    poissons_ratio = ${nu_u}
  []
  [ini_stress] # total isotropic stress = cell pressure
    type = ComputeEigenstrainFromInitialStress
    initial_stress = '-${p0} 0 0  0 -${p0} 0  0 0 -${p0}'
    eigenstrain_name = ini_stress
  []
  [stress]
    type = ComputeMultiPlasticityStress
    plastic_models = j2
    ep_plastic_tolerance = 1e-9
    tangent_operator = nonlinear
    perform_finite_strain_rotations = false
  []
[]

[AuxVariables]
  [f_j2]
    order = CONSTANT
    family = MONOMIAL
  []
  [j2_int]
    order = CONSTANT
    family = MONOMIAL
  []
[]

[AuxKernels]
  [f_j2]
    type = MaterialStdVectorAux
    property = plastic_yield_function
    index = 0
    variable = f_j2
  []
  [j2_int]
    type = MaterialStdVectorAux
    property = plastic_internal_parameter
    index = 0
    variable = j2_int
  []
[]

[Postprocessors]
  [s_xx]
    type = ElementAverageValue
    variable = stress_xx
  []
  [s_yy]
    type = ElementAverageValue
    variable = stress_yy
  []
  [s_zz]
    type = ElementAverageValue
    variable = stress_zz
  []
  [sigma_a] # axial stress, compression positive (drives the lateral pressure)
    type = ParsedPostprocessor
    expression = '-s_zz'
    pp_names = s_zz
  []
  [p] # total mean stress
    type = ParsedPostprocessor
    expression = '-(s_xx + s_yy + s_zz) / 3'
    pp_names = 's_xx s_yy s_zz'
  []
  [q]
    type = ParsedPostprocessor
    expression = 's_xx - s_zz'
    pp_names = 's_xx s_zz'
  []
  [e_xx]
    type = ElementAverageValue
    variable = strain_xx
    outputs = none
  []
  [e_yy]
    type = ElementAverageValue
    variable = strain_yy
    outputs = none
  []
  [e_zz]
    type = ElementAverageValue
    variable = strain_zz
    outputs = none
  []
  [eps_axial] # compression positive
    type = ParsedPostprocessor
    expression = '-e_zz'
    pp_names = e_zz
  []
  [eps_v] # volumetric strain, compression positive (~0: undrained)
    type = ParsedPostprocessor
    expression = '-(e_xx + e_yy + e_zz)'
    pp_names = 'e_xx e_yy e_zz'
  []
  [f_j2]
    type = ElementAverageValue
    variable = f_j2
  []
  [j2_int]
    type = ElementAverageValue
    variable = j2_int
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
  petsc_options_iname = '-pc_type'
  petsc_options_value = 'lu'
  nl_abs_tol = 1e-6
  nl_rel_tol = 1e-10
  dt = ${fparse 1 / n_steps}
  end_time = 1
[]

[Outputs]
  csv = true
[]
