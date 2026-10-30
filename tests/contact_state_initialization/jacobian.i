[Mesh]
  type = FileMesh
  file = ../evolving_tempering/topology_3d.msh
[]
[Problem]
  kernel_coverage_check = false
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
  [ux]
    type = ParsedFunction
    expression = '.02*x + .01*z'
  []
  [uy]
    type = ParsedFunction
    expression = '.01*y'
  []
  [uz]
    type = ParsedFunction
    expression = '-.1*z'
  []
[]
[ICs]
  [x]
    type = FunctionIC
    variable = disp_x
    function = ux
  []
  [y]
    type = FunctionIC
    variable = disp_y
    function = uy
  []
  [z]
    type = FunctionIC
    variable = disp_z
    function = uz
  []
[]
[Materials]
  [geometry]
    type = TFEMGeometryMaterial
    block = 'floating single corner embedded'
    J_min = 2
    disp_x = disp_x
    disp_y = disp_y
    disp_z = disp_z
  []
  [contact]
    type = TemperedContactMaterial
    block = 'floating single corner embedded'
    disp_x = disp_x
    disp_y = disp_y
    disp_z = disp_z
    k_n = 1000
    friction_model = none
    initial_contact_closure = .2
  []
  [dummy]
    type = GenericConstantMaterial
    block = bulk
    prop_names = dummy
    prop_values = 0
  []
[]
[Kernels]
  [x]
    type = TemperedRedbackStressDivergenceTensors
    variable = disp_x
    component = 0
    block = 'floating single corner embedded'
    disp_x = disp_x
    disp_y = disp_y
    disp_z = disp_z
  []
  [y]
    type = TemperedRedbackStressDivergenceTensors
    variable = disp_y
    component = 1
    block = 'floating single corner embedded'
    disp_x = disp_x
    disp_y = disp_y
    disp_z = disp_z
  []
  [z]
    type = TemperedRedbackStressDivergenceTensors
    variable = disp_z
    component = 2
    block = 'floating single corner embedded'
    disp_x = disp_x
    disp_y = disp_y
    disp_z = disp_z
  []
[]
[Preconditioning]
  [smp]
    type = SMP
    full = true
  []
[]
[Executioner]
  type = Steady
  solve_type = NEWTON
  nl_max_its = 1
  petsc_options = '-snes_test_jacobian -snes_force_iteration'
  petsc_options_iname = '-snes_type -ksp_type -pc_type -snes_convergence_test'
  petsc_options_value = 'ksponly preonly none skip'
[]
[Outputs]
  console = true
[]
