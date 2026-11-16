# Rate-independent J2 history initialization

`InitializedMultiPlasticityStress` inherits MOOSE's `ComputeMultiPlasticityStress`.
Only initialization and initial-state validation are extended; stress integration
and the consistent tangent remain MOOSE's implementation. The original J2 interface remains supported. Additional plastic models, elastic
history, optional damage and finite-strain options are described in
[the extended material documentation](../initialized_materials/README.md).

Pair it with `InitializedIncrementalStrain`, replacing the automatically generated
strain material. Use explicit `StressDivergenceTensors` kernels, as in
`continuation.i`.

## Import interface

On the stress material:

- `initial_stress`: nine stress functions.
- `initial_elastic_strain`: nine elastic strain functions.
- `initial_plastic_strain`: nine plastic strain functions.
- `initial_eqv_plastic_strain`: one accumulated equivalent plastic strain function.

On the strain material:

- `initial_total_strain`: nine total strain functions. Mechanical strain is set to
  the same tensor because this first version excludes eigenstrains.

Tensor ordering is **xx xy xz yx yy yz zx zy zz**. Off-diagonal entries are tensor
shear strains, not engineering shear strains. Both symmetric entries must be
provided. Every omitted tensor and the accumulated scalar default to zero.
Functions are evaluated at the simulation start time and reference quadrature
point. `IndexedPiecewiseConstantFromCSV` functions with element mapping use exact
element lookup, matching Redback's existing bulk-history importer.

For example, with separately defined spatial functions:

```text
[Materials]
  [strain]
    type = InitializedIncrementalStrain
    initial_total_strain = 't_xx t_xy t_xz t_xy t_yy t_yz t_xz t_yz t_zz'
  []
  [stress]
    type = InitializedMultiPlasticityStress
    plastic_models = j2
    ep_plastic_tolerance = 1e-9
    initial_stress = 's_xx s_xy s_xz s_xy s_yy s_yz s_xz s_yz s_zz'
    initial_elastic_strain = 'e_xx e_xy e_xz e_xy e_yy e_yz e_xz e_yz e_zz'
    initial_plastic_strain = 'p_xx p_xy p_xz p_xy p_yy p_yz p_xz p_yz p_zz'
    initial_eqv_plastic_strain = accumulated_eqv
  []
[]
```

Restore displacement initial conditions on the **original reference mesh**, with
boundary conditions and loads consistent with the imported state. Set
`Executioner/start_time` and loading functions to continue at the intended point
in the loading history. The class does not infer displacement from strain, reset
the reference mesh, or construct an equilibrated field from arbitrary data.

The import checks finite symmetric tensors, traceless J2 plastic strain,
nonnegative accumulated strain no smaller than the equivalent norm of the final
plastic tensor, and yield admissibility. On the first timestep it checks
`sigma = C:epsilon_elastic`, `epsilon_mechanical = epsilon_elastic + epsilon_plastic`,
and `epsilon_total = sym(grad(u_initial))`. Elasticity must match the source state.
`initial_state_tolerance` on each material controls an absolute-plus-relative
comparison (default `1e-8`); yield admissibility uses the J2 user object's existing
yield-function tolerance. These local checks do not establish global equilibrium.

Eigenstrains, global strain offsets, volumetric locking correction, Cosserat
mechanics, are outside this small-strain example. Original-
reference mode requires the same unmodified small-strain kinematics in the source
run. Updated-reference imports are opt-in, as described below.
Tensor export must preserve the actual quadrature-point state or use a justified
projection. Element-average visualization fields generally cannot reproduce a
nonuniform quadrature-point history exactly.

The input in the home directory still starts from zero. Its additional auxiliary
outputs expose all six independent components of stress, total strain, elastic
strain and plastic strain, plus accumulated equivalent plastic strain. They are
visualization/export aids; they are not a complete automatic restart mechanism.
Existing MOOSE checkpoint/restart remains available when the mesh and model are
compatible.

## Validation

Activate the same `moose` conda environment used for Redback, then run:

```sh
cd redback
./run_tests --re=initialized_j2 -j 2
```

`verify_continuation.py` compares zero-state initialization against the unmodified
MOOSE material, then imports states after forward plastic loading and after
reverse yielding. It compares all independent stress/strain components and the
accumulated internal variable, including the initial output and subsequent
unloading/reloading. Both perfect plasticity and exponential isotropic hardening
are covered. Imported displacement is affine and the mesh has interior unknowns,
so continuation also exercises the global equilibrium solve. Negative tests
reject malformed tensors, negative accumulation, incompatible elastic states,
missing displacement history and stress outside the yield surface.

### PFEM updated-reference mode

`InitializedIncrementalStrain/reset_reference = true` explicitly enables
incremental small-strain accumulation on a mesh updated to the last accepted
geometry. Import all four tensors and accumulated plastic strain, and reset
incremental displacement ICs to zero. The first-step check then requires a zero
initial displacement gradient instead of equating historical strain to that
zero gradient. Stress/elasticity consistency, strain decomposition, symmetry,
plastic incompressibility, and yield checks remain active. The default remains
original-reference mode. This option does not provide objective finite-rotation
plasticity. The continuation verification now exercises both modes during
plastic loading, unloading, reverse yielding, and hardening.
