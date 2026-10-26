# ComputeHSElasticityTensor: drained triaxial unloading/reloading at constant cell pressure.
# Dense Hostun sand (PLAXIS Material Models Manual, Table 17-2): E_ur_ref = 90 MPa, nu_ur = 0.2,
# m = 0.5, c = 0, phi = 41 deg, p_ref = 100 kPa.
# Unit cube, rollers on x = 0, y = 0, z = 0, cell pressure sigma'_3 = 300 kPa on x = 1 and y = 1,
# axial displacement on z = 1. Initial isotropic stress 300 kPa (ComputeEigenstrainFromInitialStress)
# in the first step [0, 1], without loading. Axial strain (compression positive):
# 0 -> 5e-4 (t = 1 -> 6) -> 1e-4 (t = 6 -> 10) -> 8e-4 (t = 10 -> 17), all elastic (q << q_f).
# The lateral stress stays the minor principal stress sigma'_3 = -300 kPa, so
#   E = E_ur(300 kPa) = 90 sqrt(3) = 155.885 MPa,   q = sigma_a - sigma_r = E * eps_a exactly,
# whatever the step (the one-step lag has no effect at constant sigma'_3).

p0 = 300e3
dt = 1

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
  [eps_a_fn] # axial strain, compression positive
    type = PiecewiseLinear
    x = '0 1 6 10 17'
    y = '0 0 5e-4 1e-4 8e-4'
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
  [Pressure]
    [cell]
      boundary = 'right top'
      factor = ${p0}
      use_displaced_mesh = false
    []
  []
[]

[UserObjects]
  [coh]
    type = SolidMechanicsHardeningConstant
    value = 1e3
  []
  [phi]
    type = SolidMechanicsHardeningConstant
    value = 41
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
    mc_tip_smoother = 300
    mc_edge_smoother = 25
    yield_function_tolerance = 1e-3
    internal_constraint_tolerance = 1e-9
  []
[]

[Materials]
  [elasticity]
    type = ComputeHSElasticityTensor
    Eur_ref = 90e6
    nu_ur = 0.2
    p_ref = 100e3
    m = 0.5
    cohesion = 0
    friction_angle = 41
    min_confining_stress = 10e3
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
  [E]
    order = CONSTANT
    family = MONOMIAL
  []
[]

[AuxKernels]
  [E]
    type = MaterialRealAux
    property = hs_youngs_modulus
    variable = E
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
  [sigma_3] # cell (lateral) stress, compression positive
    type = ParsedPostprocessor
    expression = '-s_xx'
    pp_names = 's_xx'
  []
  [q] # deviator sigma_a - sigma_r, compression positive
    type = ParsedPostprocessor
    expression = 's_xx - s_zz'
    pp_names = 's_xx s_zz'
  []
  [e_zz]
    type = ElementAverageValue
    variable = strain_zz
    outputs = none
  []
  [eps_a] # axial strain, compression positive
    type = ParsedPostprocessor
    expression = '-e_zz'
    pp_names = 'e_zz'
  []
  [E] # Young's modulus used in the step (from the old stress)
    type = ElementAverageValue
    variable = E
  []
[]

[Executioner]
  type = Transient
  solve_type = NEWTON
  petsc_options_iname = '-pc_type'
  petsc_options_value = 'lu'
  nl_abs_tol = 1e-6
  nl_rel_tol = 1e-10
  dt = ${dt}
  end_time = 17
[]

[Outputs]
  csv = true
[]
