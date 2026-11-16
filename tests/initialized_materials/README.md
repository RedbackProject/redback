# Rate-independent materials, optional damage, and history transfer

`InitializedElasticStress` uses MOOSE's incremental elastic update.
`InitializedMultiPlasticityStress` uses MOOSE's rate-independent multi-surface
return mapping, including `SolidMechanicsPlasticJ2`,
`SolidMechanicsPlasticDruckerPrager`, and combinations of compatible MOOSE plastic
models. There is no viscosity parameter in these updates. MOOSE's Drucker-Prager
cohesion, friction and dilation hardening objects configure the yield/flow laws;
angles follow the MOOSE hardening object's conventions (see `drucker_prager.i`).
The unsmoothed DP cone has an apex: difficult apex-return paths may require
MOOSE's hyperbolic DP model or a different loading/substepping setup.

## Restoring constitutive state

Pair either material with `InitializedIncrementalStrain`, or with
`InitializedFiniteStrain` for a corotational update on an updated reference mesh.
For finite-strain plasticity, set both `finite_strain = true` and
`perform_finite_strain_rotations = true` on the stress material. Updated-reference
imports require zero incremental displacement gradients. Original-reference
small-strain imports require displacement ICs compatible with total strain.

Stress-material parameters:

- `initial_stress`: nine tensor component functions.
- `initial_elastic_strain`: nine tensor component functions.
- Plasticity also takes `initial_plastic_strain` and
  `initial_internal_parameters` (one function per `plastic_models` entry, in the
  same order). These are the actual MOOSE model internal variables, not norms
  recomputed from plastic strain. For a single J2 model,
  `initial_eqv_plastic_strain` remains a mutually exclusive compatibility alias.

The strain material takes `initial_total_strain`. Tensor order is
`xx xy xz yx yy yz zx zy zz`, using tensor shear strain, not engineering shear.
Defaults are zero. J2-specific tracelessness and accumulated-strain checks apply
only to a single J2 model; DP volumetric plastic strain is allowed. All imported
internal variables must be finite; their physical meanings and admissible ranges
remain model-specific. All yield surfaces are checked using their own tolerance.
The first step checks stress/elastic-strain consistency and strain decomposition.

Eigenstrains, global strain offsets, volumetric locking correction and Cosserat
mechanics are excluded by these history-import paths. With anisotropic elasticity,
express the elasticity tensor in the imported reference frame; no historical
material-axis rotation is inferred.

## Optional, separate MOOSE damage objects

Damage is separate from the material law. `RedbackDamageStress` consumes any
compatible **non-AD** stress material's stress, `Jacobian_mult` and rotation
increment, and calls an optional MOOSE `DamageBase` material. Use a distinct
property prefix for the effective and nominal systems:

```text
[Materials]
  [strain]
    type = InitializedIncrementalStrain
    base_name = effective
  []
  [elasticity]
    type = ComputeIsotropicElasticityTensor
    base_name = effective
    youngs_modulus = 640
    poissons_ratio = .35
  []
  [stress]
    type = InitializedElasticStress # or InitializedMultiPlasticityStress
    base_name = effective
  []
  [nominal]
    type = RedbackDamageStress
    effective_base_name = effective
    damage_model = damage
  []
  [damage]
    type = InitializedScalarDamage
    initial_damage = 0.2
    # prescribed_damage = damage_driver # optional auxiliary/staggered field
  []
[]
```

The mechanics kernels consume the nominal `stress` and `Jacobian_mult`. Remove
`damage_model` to disable damage; the adapter then passes through the effective
properties. Or omit the adapter altogether in a normal undamaged model.
All three examples (`elastic.i`, `j2.i`, `drucker_prager.i`) use the same adapter.
Unprefixed legacy Redback stress models can use `effective_base_name = ''` and a
nonempty nominal `base_name`; point their mechanics kernels at the nominal
properties. Do not combine built-in legacy degradation with an external damage
model unless double degradation is intentional.

`InitializedScalarDamage` derives from MOOSE `ScalarDamageBase`. It imports
`initial_damage`, then takes the irreversible maximum of old damage and optional
`prescribed_damage`, bounded by `maximum_damage`. The driver must be in [0,1].
This is a history-aware prescribed damage model, not a new damage evolution law.
It can also be used by MOOSE `ComputeDamageStress` or other `DamageBase` consumers.
Other MOOSE damage models can be selected through the same adapter; their own
history variables still need appropriate initialization or checkpoint recovery.

MOOSE scalar damage applies `sigma_nominal = (1-d) sigma_effective`; its Jacobian
uses `max(1-d, residual_stiffness_fraction)`. Thus scalar damage reduces nominal
stiffness and nominal yield strength together; it does not independently change
friction or dilation angles. At d=1 stress is zero but MOOSE can retain a small
numerical tangent. The effective stress remains stored separately even at complete
damage. A prescribed damage driver uses fixed-damage mechanics tangents; use an
auxiliary field or staggered scheme, not an assumed fully coupled damage Jacobian.

**Transfer effective stress, elastic/total/plastic strains, every model internal
variable, and damage together.** The nominal stress alone is insufficient at
complete damage. The effective tensors have the `effective_` prefix in these
examples, but upstream `ComputeMultiPlasticityStress` declares `plastic_strain`
and `plastic_internal_parameter` without a prefix. Do not place two independent
multi-plasticity systems on the same block without resolving those upstream
property-name collisions. Export internal variables with `MaterialStdVectorAux`.

## Nonlocal damage to spread localisation

Select `InitializedNonlocalDamage`, a history-initialized version of MOOSE
`NonlocalDamage`, and MOOSE's `RadialAverage` user object. The local material law
is unchanged. See the runnable `nonlocal_elastic.i` example:

```text
[UserObjects]
  [average_damage]
    type = RadialAverage
    prop_name = local_damage
    radius = 0.6
    weights = constant
    execute_on = 'INITIAL TIMESTEP_END'
    # block = bulk # Restrict averaging to the intended connected material region.
  []
[]
[Materials]
  [damage]
    type = InitializedScalarDamage
    damage_index_name = local_damage
    initial_damage = local_damage_history
    prescribed_damage = damage_driver
  []
  [nonlocal_damage]
    type = InitializedNonlocalDamage
    local_damage_model = damage
    average_UO = average_damage
    damage_index_name = nonlocal_damage
    initial_damage = nonlocal_damage_history
  []
  [nominal]
    type = RedbackDamageStress
    effective_base_name = effective
    damage_model = nonlocal_damage
  []
[]
```

The radius is in mesh length units and defines the averaging length scale. Choose
it from the intended material/process-zone scale, resolve it with the mesh, and
check mesh and timestep sensitivity. It is not automatic mesh objectivity.
`RadialAverage` is Euclidean: restrict its blocks/regions to avoid averaging
across unrelated bodies, voids or contact gaps. This MOOSE version averages
quadrature-point samples without quadrature-volume weighting, so strongly
nonuniform meshes need particular care. `weights` also supports linear/cosine
radial weighting.

The illustrated schedule is staggered: averages built at timestep end are used
on the next step. On transfer, restore **both** local and nonlocal damage and
execute the average at INITIAL to rebuild its spatial cache on the receiving
mesh. Nonlocal damage is irreversible. The initialized damage objects require
`use_old_damage = false`; a separately lagged stress degradation would require
an additional older damage history level.

## CSV handoff (including damage when applicable)

The standalone `scripts/material_history.py` converts a headed per-element CSV
into a headerless table and an input overlay using the existing
`IndexedPropertyReadFile` / `IndexedPiecewiseConstantFromCSV` exact-element lookup.
It requires damage columns when damage is enabled; it never silently resets them.

```sh
python3 scripts/material_history.py exported.csv history.i --blocks bulk \
  --plastic-models 1 --damage --nonlocal-damage
./redback-opt -i model.i history.i Executioner/start_time=2
```

Use `--plastic-models 0` for elasticity, omit `--nonlocal-damage` for local damage,
and omit both damage flags for undamaged mechanics. The script docstring lists
the CSV columns; `--help` also describes material-block naming overrides. Rows
must use the receiving mesh's exact element centroids and material state in its
reference frame. Restore compatible displacement/BC history or select the
updated-reference mode explicitly. This utility does not alter those choices.

An element-average visualization field is **not** an exact transfer of a
nonuniform quadrature-point state. The tested CSV path uses homogeneous element
state (one quadrature point in the spatial nonlocal test). For general meshes,
preserve QP state through MOOSE checkpoint/restart, or supply and validate a
suitable projection. The contact campaign's existing legacy J2 renderer is not
a general model-selection interface; use the explicit material inputs and
history overlay here for these new MOOSE materials.

## Verification

```sh
./run_tests --re='initialized_materials|initialized_j2|contact_state_initialization|evolving_tempering' -j 4
```

The numerical tests compare uninterrupted and imported histories through loading
and unloading, with original/reset references, and with damage enabled/disabled.
DP tests require nonzero volumetric plastic flow. CSV tests restore all tensors,
internal variables and damage. The spatial nonlocal test demonstrates damage
spreading from a damaged element into its undamaged neighbour, and checks
continuation after independent local/nonlocal damage import.
