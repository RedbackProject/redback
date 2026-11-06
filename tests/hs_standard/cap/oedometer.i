# Oedometric compression from a normally consolidated state, with the Hardening Soil shear and cap
# surfaces. Loose Hostun sand by default. The initial stress (sv0 vertical, K0 sv0 horizontal) lies
# on both surfaces: by default it is isotropic at the initial preconsolidation pressure pp0 = p0; an
# anisotropic K0 stress needs the initial internal parameters of the surfaces (test oedometer_k0).

p0 = 20e3
sv0 = ${p0}
K0 = 1
E50 = 20e6
Eur = 60e6
m = 0.65
phi = 34
psi = 0
M = 1.238014
KsKc = 2.110554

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
    generate_output = 'stress_xx stress_zz strain_zz'
  []
[]

[Functions]
  [eps_a_fn] # axial strain, compression positive
    type = PiecewiseLinear
    x = '0 1 101'
    y = '0 0 0.05'
  []
  [u_axial]
    type = ParsedFunction
    expression = '-eps_a'
    symbol_names = eps_a
    symbol_values = eps_a_fn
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
  [z1]
    type = FunctionDirichletBC
    variable = disp_z
    boundary = front
    function = u_axial
  []
  [x1]
    type = DirichletBC
    variable = disp_x
    boundary = right
    value = 0
  []
  [y1]
    type = DirichletBC
    variable = disp_y
    boundary = top
    value = 0
  []
[]

[UserObjects]
  [hs]
    type = SolidMechanicsPlasticHSShear
    E50_ref = ${E50}
    Eur_ref = ${Eur}
    p_ref = 100e3
    m = ${m}
    friction_angle = ${phi}
    dilation_angle = ${psi}
    failure_ratio = 0.9
    min_confining_stress = 10e3
    yield_function_tolerance = 1e-3
    internal_constraint_tolerance = 1e-10
  []
  [cap]
    type = SolidMechanicsPlasticHSCap
    M = ${M}
    Ks_over_Kc = ${KsKc}
    Eur_ref = ${Eur}
    nu_ur = 0.2
    p_ref = 100e3
    m = ${m}
    friction_angle = ${phi}
    pp0 = ${p0}
    yield_function_tolerance = 1e-3
    internal_constraint_tolerance = 1e-10
  []
  [cap_default_pp0] # same cap with the default pp0 = 1e-2 p_ref (test oedometer_k0)
    type = SolidMechanicsPlasticHSCap
    M = ${M}
    Ks_over_Kc = ${KsKc}
    Eur_ref = ${Eur}
    nu_ur = 0.2
    p_ref = 100e3
    m = ${m}
    friction_angle = ${phi}
    yield_function_tolerance = 1e-3
    internal_constraint_tolerance = 1e-10
  []
  inactive = cap_default_pp0
[]

[Materials]
  [elasticity]
    type = ComputeHSElasticityTensor
    Eur_ref = ${Eur}
    nu_ur = 0.2
    p_ref = 100e3
    m = ${m}
    friction_angle = ${phi}
    min_confining_stress = 10e3
  []
  [stress]
    type = ComputeMultiPlasticityStressInitial
    initial_stress = '-${fparse K0 * sv0} 0 0  0 -${fparse K0 * sv0} 0  0 0 -${sv0}'
    plastic_models = 'hs cap'
    deactivation_scheme = safe
    ep_plastic_tolerance = 1e-10
    tangent_operator = nonlinear
    perform_finite_strain_rotations = false
  []
[]

[AuxVariables]
  [gamma_p]
    order = CONSTANT
    family = MONOMIAL
  []
  [eps_vc]
    order = CONSTANT
    family = MONOMIAL
  []
[]

[AuxKernels]
  [gamma_p]
    type = MaterialStdVectorAux
    property = plastic_internal_parameter
    index = 0
    variable = gamma_p
  []
  [eps_vc]
    type = MaterialStdVectorAux
    property = plastic_internal_parameter
    index = 1
    variable = eps_vc
  []
[]

[Postprocessors]
  [s_xx]
    type = ElementAverageValue
    variable = stress_xx
    outputs = none
  []
  [s_zz]
    type = ElementAverageValue
    variable = stress_zz
    outputs = none
  []
  [e_zz]
    type = ElementAverageValue
    variable = strain_zz
    outputs = none
  []
  [s_a] # axial stress, compression positive
    type = ParsedPostprocessor
    expression = '-s_zz'
    pp_names = 's_zz'
  []
  [s_r] # radial stress, compression positive
    type = ParsedPostprocessor
    expression = '-s_xx'
    pp_names = 's_xx'
  []
  [eps_a] # axial strain, compression positive
    type = ParsedPostprocessor
    expression = '-e_zz'
    pp_names = 'e_zz'
  []
  [gamma_p]
    type = ElementAverageValue
    variable = gamma_p
  []
  [eps_vc]
    type = ElementAverageValue
    variable = eps_vc
  []
  [pp] # Eqn 6-27 integrated (c = 0): pp^(1-m) = pp0^(1-m) + (1-m) eps_vc / (H p_ref^m)
    type = ParsedPostprocessor
    expression = '(pp0^(1 - m) + (1 - m) * eps_vc * Ksref / ((KsKc - 1) * pref^m))^(1 / (1 - m))'
    pp_names = 'eps_vc'
    constant_names = 'pp0 m pref Ksref KsKc'
    constant_expressions = '${p0} ${m} 100e3 ${fparse Eur / (3 * (1 - 2 * 0.2))} ${KsKc}'
  []
  [nl_its]
    type = NumNonlinearIterations
    outputs = console
  []
[]

[Executioner]
  type = Transient
  solve_type = NEWTON
  petsc_options_iname = '-pc_type'
  petsc_options_value = 'lu'
  nl_abs_tol = 1e-6
  nl_rel_tol = 1e-12
  nl_max_its = 30
  dt = 0.5
  end_time = 101
[]

[Outputs]
  csv = true
[]
