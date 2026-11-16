# Triaxial compression with the Modified Cam Clay model, on one element.
# The initial stress is isotropic, p0, and the preconsolidation pressure is pc0.
# Drained test (default): constant radial stress p0, axial compression.
# Undrained test (BCs/inactive=Pressure): constant volume, with the radial strain equal to minus
# half the axial strain.

p0 = 200e3 # initial effective mean pressure (Pa)
pc0 = 200e3 # initial preconsolidation pressure (Pa)
M = 1.0 # slope of the critical state line
# Modified compression and swelling indices lambda / v0 and kappa / v0, for lambda = 0.2,
# kappa = 0.04 and the specific volume v0 = 2
lambda_star = 0.1
kappa_star = 0.02
hardening_rate = ${fparse 1 / (lambda_star - kappa_star)}
poissons_ratio = 0.3
eps_a_max = 0.1 # final axial strain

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
    generate_output = 'stress_xx stress_yy stress_zz strain_xx strain_yy strain_zz'
  []
[]

[BCs]
  inactive = 'undrained_x undrained_y'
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
    function = '-${eps_a_max} * t'
  []
  [Pressure]
    [lateral]
      boundary = 'right top'
      factor = ${p0}
      use_displaced_mesh = false
    []
  []
  [undrained_x]
    type = FunctionDirichletBC
    variable = disp_x
    boundary = right
    function = '0.5 * ${eps_a_max} * t'
  []
  [undrained_y]
    type = FunctionDirichletBC
    variable = disp_y
    boundary = top
    function = '0.5 * ${eps_a_max} * t'
  []
[]

[AuxVariables]
  [eps_vp]
    order = CONSTANT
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

[UserObjects]
  [pc_law] # pc = -pc0 * exp(-hardening_rate * eps_vp), with eps_vp < 0 in compaction
    type = SolidMechanicsHardeningExponential
    value_0 = -${pc0}
    value_residual = 0
    rate = ${hardening_rate}
  []
  [ts_law]
    type = SolidMechanicsHardeningExponential
    value_0 = 0
    value_residual = 0
    rate = 0
  []
  [mcc]
    type = SolidMechanicsPlasticModifiedCamClay
    CSL = ${M}
    preconsolidation = pc_law
    tensile_strength = ts_law
    # The yield function is in Pa^2: 1 Pa^2 is an error of pc0 * 5e-6 Pa on the stress
    yield_function_tolerance = 1
    internal_constraint_tolerance = 1e-10
  []
[]

[Materials]
  [elasticity]
    type = ComputeCamClayElasticityTensor
    kappa_star = ${kappa_star}
    poissons_ratio = ${poissons_ratio}
    min_pressure = 1e3 # Pa
  []
  [stress]
    type = ComputeMultiPlasticityStressInitial
    initial_stress = '-${p0} 0 0  0 -${p0} 0  0 0 -${p0}'
    plastic_models = mcc
    ep_plastic_tolerance = 1e-10
    max_NR_iterations = 50
    min_stepsize = 1e-4
    tangent_operator = nonlinear
    perform_finite_strain_rotations = false
  []
[]

[Postprocessors]
  [s_xx]
    type = ElementAverageValue
    variable = stress_xx
    outputs = none
  []
  [s_yy]
    type = ElementAverageValue
    variable = stress_yy
    outputs = none
  []
  [s_zz]
    type = ElementAverageValue
    variable = stress_zz
    outputs = none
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
  [eps_vp_avg]
    type = ElementAverageValue
    variable = eps_vp
    outputs = none
  []
  # Outputs, positive in compression: stresses in kPa, strains in %
  [eps_a]
    type = ParsedPostprocessor
    expression = '-100 * e_zz'
    pp_names = e_zz
  []
  [eps_v]
    type = ParsedPostprocessor
    expression = '-100 * (e_xx + e_yy + e_zz)'
    pp_names = 'e_xx e_yy e_zz'
  []
  [p]
    type = ParsedPostprocessor
    expression = '-(s_xx + s_yy + s_zz) / 3e3'
    pp_names = 's_xx s_yy s_zz'
  []
  [q]
    type = ParsedPostprocessor
    expression = '(s_xx - s_zz) / 1e3'
    pp_names = 's_xx s_zz'
  []
  [pc]
    type = ParsedPostprocessor
    expression = '${pc0} * exp(-${hardening_rate} * eps_vp_avg) / 1e3'
    pp_names = eps_vp_avg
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
  nl_max_its = 20
  dt = 0.05
  end_time = 1
[]

[Outputs]
  csv = true
[]
