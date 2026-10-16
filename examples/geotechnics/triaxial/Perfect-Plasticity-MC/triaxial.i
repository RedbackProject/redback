# Drained triaxial test on one element, Mohr-Coulomb (ComputeMultiPlasticityStress).

# the run_paths.Py file is running different loading cases

#these parameters are overriden by the run_paths.py script
p0 = 100e3 # initial isotropic (confining) stress (Pa, compression positive)
K = 0 # stress path parameter d(sigma_r)/d(sigma_zz)
eps_max = -0.05 # final axial strain (< 0 compression, > 0 extension)
n_steps = 200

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
    generate_output = 'stress_xx stress_yy stress_zz strain_zz'
  []
[]

[Functions]
  [axial_disp]
    type = ParsedFunction
    expression = 'eps_max * t'
    symbol_names = eps_max
    symbol_values = ${eps_max}
  []
  [lateral_pressure] # sigma_r (Pa, compression positive); p0 until sigma_zz is available
    type = ParsedFunction
    expression = 'if(sa > 0, p0 + K * (sa - p0), p0)'
    symbol_names = 'sa p0 K'
    symbol_values = 'sigma_zz ${p0} ${K}'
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
  # Sand of PLAXIS Tutorial 1 (c' = 1 kPa, phi' = 30 deg, psi = 0)
  [coh]
    type = SolidMechanicsHardeningConstant
    value = 1e3
  []
  [phi]
    type = SolidMechanicsHardeningConstant
    value = 30
    convert_to_radians = true
  []
  [psi]
    type = SolidMechanicsHardeningConstant
    value = 0
    convert_to_radians = true
  []
  [mc]
    type = SolidMechanicsPlasticMohrCoulomb
    cohesion = coh
    friction_angle = phi
    dilation_angle = psi
    mc_tip_smoother = 300 # Pa, < c cos(phi)
    mc_edge_smoother = 25 # deg, must stay < 30 (singular at 30)
    yield_function_tolerance = 1e-3
    internal_constraint_tolerance = 1e-9
  []
[]

[Materials]
  [elasticity]
    type = ComputeIsotropicElasticityTensor
    youngs_modulus = 13e6
    poissons_ratio = 0.3
  []
  [ini_stress]
    type = ComputeEigenstrainFromInitialStress
    initial_stress = '-${p0} 0 0  0 -${p0} 0  0 0 -${p0}'
    eigenstrain_name = ini_stress
  []
  [stress]
    type = ComputeMultiPlasticityStress
    plastic_models = mc
    ep_plastic_tolerance = 1e-9
    tangent_operator = nonlinear
    perform_finite_strain_rotations = false
  []
[]

[AuxVariables]
  [f_mc]
    order = CONSTANT
    family = MONOMIAL
  []
  [mc_int]
    order = CONSTANT
    family = MONOMIAL
  []
[]

[AuxKernels]
  [f_mc]
    type = MaterialStdVectorAux
    property = plastic_yield_function
    index = 0
    variable = f_mc
  []
  [mc_int]
    type = MaterialStdVectorAux
    property = plastic_internal_parameter
    index = 0
    variable = mc_int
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
  [sigma_zz] # axial stress, compression positive (drives the lateral pressure)
    type = ParsedPostprocessor
    expression = '-s_zz'
    pp_names = s_zz
  []
  [p]
    type = ParsedPostprocessor
    expression = '-(s_xx + s_yy + s_zz) / 3'
    pp_names = 's_xx s_yy s_zz'
  []
  [q]
    type = ParsedPostprocessor
    expression = 's_xx - s_zz'
    pp_names = 's_xx s_zz'
  []
  [eps_a] # axial strain, compression positive
    type = ElementAverageValue
    variable = strain_zz
    outputs = none
  []
  [eps_axial]
    type = ParsedPostprocessor
    expression = '-eps_a'
    pp_names = eps_a
  []
  [f_mc]
    type = ElementAverageValue
    variable = f_mc
  []
  [mc_int]
    type = ElementAverageValue
    variable = mc_int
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
  exodus = true
[]
