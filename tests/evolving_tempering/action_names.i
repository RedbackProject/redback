!include ../contact_state_initialization/jacobian.i

[Kernels]
  active = ''
[]
[RedbackMechAction]
  [solid]
    block = 'floating single'
    disp_x = disp_x
    disp_y = disp_y
    disp_z = disp_z
    finite_strain_reference = true
    use_displaced_mesh = false
  []
  [legacy_contact]
    block = 'corner embedded'
    disp_x = disp_x
    disp_y = disp_y
    disp_z = disp_z
    finite_strain_reference = true
    use_displaced_mesh = false
  []
[]
