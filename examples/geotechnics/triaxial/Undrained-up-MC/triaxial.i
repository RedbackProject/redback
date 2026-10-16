# Undrained triaxial test on one element, COUPLED u-p: effective stress Mohr-Coulomb
# (ComputeMultiPlasticityStress) + pore water pressure (PorousFlow), i.e. PLAXIS "Undrained A".
#

p0_eff = 100e3 # initial isotropic EFFECTIVE stress p'0 (Pa, compression positive)
u0 = 0 # initial pore pressure = back pressure (Pa, compression positive)
K = 0 # stress path parameter d(sigma_r)/d(sigma_a), total stresses
eps_max = -0.05 # final axial strain (< 0 compression, > 0 extension)
dp_cell = 0 # total stress ramp added on the lateral AND axial faces (Pa), stress-controlled path
n_steps = 200
psi = 0 # dilation angle (deg)

# pore water and skeleton
Kw = 2.2e9 # water bulk modulus (Pa)
porosity = 0.4
M = ${fparse Kw / porosity} # Biot modulus (alpha = 1, incompressible grains): 5.5 GPa
pc0 = ${fparse p0_eff + u0} # initial total cell pressure (Pa)

[Mesh]
  type = GeneratedMesh
  dim = 3
[]

[GlobalParams]
  displacements = 'disp_x disp_y disp_z'
  PorousFlowDictator = dictator
  biot_coefficient = 1
[]

[Variables]
  [porepressure] # pore pressure u (Pa, compression positive)
    initial_condition = ${u0}
    scaling = ${M} # mass residual (volume/s) x M -> Pa/s (see header)
  []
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

[Kernels]
  [poro_x] # -alpha u I in the total stress
    type = PorousFlowEffectiveStressCoupling
    variable = disp_x
    component = 0
  []
  [poro_y]
    type = PorousFlowEffectiveStressCoupling
    variable = disp_y
    component = 1
  []
  [poro_z]
    type = PorousFlowEffectiveStressCoupling
    variable = disp_z
    component = 2
  []
  [mass] # (u - u_old) / (M dt) + alpha (eps_v - eps_v_old) / dt = 0 (volume balance, no flux)
    type = PorousFlowFullySaturatedMassTimeDerivative
    variable = porepressure
    coupling_type = HydroMechanical
    multiply_by_density = false
  []
[]

[UserObjects]
  [dictator]
    type = PorousFlowDictator
    porous_flow_vars = 'porepressure disp_x disp_y disp_z'
    number_fluid_phases = 1
    number_fluid_components = 1
  []
  # Sand of PLAXIS Tutorial 1 (c' = 1 kPa, phi' = 30 deg), as ../Perfect-Plasticity-MC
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
    value = ${psi}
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

[Functions]
  [axial_disp]
    type = ParsedFunction
    expression = 'eps_max * t'
    symbol_names = eps_max
    symbol_values = ${eps_max}
  []
  [lateral_pressure] # total sigma_r (Pa, compression positive); pc0 until sigma_a is available
    type = ParsedFunction
    expression = 'if(sa > 0, pc0 + K * (sa - pc0), pc0) + dp * t'
    symbol_names = 'sa pc0 K dp'
    symbol_values = 'sigma_a ${pc0} ${K} ${dp_cell}'
  []
  [axial_pressure] # total sigma_a for the stress-controlled path (Pa, compression positive)
    type = ParsedFunction
    expression = 'pc0 + dp * t'
    symbol_names = 'pc0 dp'
    symbol_values = '${pc0} ${dp_cell}'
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
  [axial] # strain control (default)
    type = FunctionDirichletBC
    variable = disp_z
    boundary = front
    function = axial_disp
  []
  [axial_stress] # stress control (isotropic path): disable 'axial', enable this one
    type = Pressure
    variable = disp_z
    boundary = front
    function = axial_pressure
    use_displaced_mesh = false
    enable = false
  []
  [Pressure]
    [lateral] # TOTAL cell pressure: the effective stress coupling makes tractions total
      boundary = 'right top'
      function = lateral_pressure
      use_displaced_mesh = false # small strain: pressure = stress on the reference face
    []
  []
  # porepressure: no BC = zero flux on every face (impermeable)
[]


[Materials]
  # --- skeleton (effective stress)
  [elasticity]
    type = ComputeIsotropicElasticityTensor
    youngs_modulus = 13e6
    poissons_ratio = 0.3
  []
  [ini_stress] # isotropic EFFECTIVE stress p'0
    type = ComputeEigenstrainFromInitialStress
    initial_stress = '-${p0_eff} 0 0  0 -${p0_eff} 0  0 0 -${p0_eff}'
    eigenstrain_name = ini_stress
  []
  [stress]
    type = ComputeMultiPlasticityStress
    plastic_models = mc
    ep_plastic_tolerance = 1e-9
    tangent_operator = nonlinear
    perform_finite_strain_rotations = false
  []
  # --- pore water (PorousFlow, fully saturated, single phase)
  [temperature]
    type = PorousFlowTemperature
  []
  [ppss]
    type = PorousFlow1PhaseFullySaturated
    porepressure = porepressure
  []
  [eff_fluid_pressure]
    type = PorousFlowEffectiveFluidPressure
  []
  [vol_strain]
    type = PorousFlowVolumetricStrain
  []
  [porosity] # only its initial value is used, by the Biot modulus below
    type = PorousFlowPorosityConst
    porosity = ${porosity}
  []
  [biot_modulus] # 1/M = (alpha - n)(1 - alpha)/Ks + n/Kw = n/Kw (alpha = 1)
    type = PorousFlowConstantBiotModulus
    fluid_bulk_modulus = ${Kw}
    solid_bulk_compliance = 0 # irrelevant for alpha = 1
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
  [s_xx] # EFFECTIVE stresses (tension positive)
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
  [u] # pore pressure (compression positive)
    type = ElementAverageValue
    variable = porepressure
  []
  [du] # excess pore pressure
    type = ParsedPostprocessor
    expression = 'u - ${u0}'
    pp_names = u
  []
  [p_eff] # mean effective stress p'
    type = ParsedPostprocessor
    expression = '-(s_xx + s_yy + s_zz) / 3'
    pp_names = 's_xx s_yy s_zz'
  []
  [p] # mean total stress p = p' + u
    type = ParsedPostprocessor
    expression = '-(s_xx + s_yy + s_zz) / 3 + u'
    pp_names = 's_xx s_yy s_zz u'
  []
  [q]
    type = ParsedPostprocessor
    expression = 's_xx - s_zz'
    pp_names = 's_xx s_zz'
  []
  [sigma_a] # total axial stress, compression positive (drives the lateral pressure)
    type = ParsedPostprocessor
    expression = '-s_zz + u'
    pp_names = 's_zz u'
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
  [eps_v] # volumetric strain, compression positive
    type = ParsedPostprocessor
    expression = '-(e_xx + e_yy + e_zz)'
    pp_names = 'e_xx e_yy e_zz'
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
