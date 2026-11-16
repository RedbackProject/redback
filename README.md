Redback
=====
Welcome to Redback, an application developed to model multi-physics Rock mEchanics with Dissipative feedBACKs in a tightly coupled manner.

Redback is a MOOSE-based application. See the [Redback wiki](http://github.com/pou036/redback/wiki "Redback wiki") for more information

(To learn more on how to create your MOOSE application see: [http://mooseframework.com/create-an-app/](http://mooseframework.com/create-an-app/))

## Contact material branch: standalone build

The `contact_material` branch contains the contact/TFEM fixes and the history-aware
rate-independent elastic, J2 and Drucker-Prager materials, with optional local or
nonlocal MOOSE damage. See [material examples and history transfer](tests/initialized_materials/README.md).

Build from the official repository with a compatible MOOSE development environment.
The verified source revision is MOOSE `f00c24ebb3d13b9e2edf13b04088494bea8e7c27`
(2025-10-27); the local macOS ARM build uses `moose-dev` 2025.10.21, MPICH,
and PETSc 3.24.0. Dependency packages must match the target OS/architecture.
No prebuilt local executable or outer `moose_redback` repository is required.

```sh
# Activate your platform's compatible MOOSE development environment first.
git clone --branch contact_material https://github.com/RedbackProject/redback.git
git clone https://github.com/idaholab/moose.git
git -C moose checkout f00c24ebb3d13b9e2edf13b04088494bea8e7c27
git -C moose submodule update --init --recursive
export MOOSE_DIR="$PWD/moose"
make -C redback -j4
cd redback
./run_tests --re='initialized_materials|initialized_j2|contact_state_initialization|evolving_tempering' -j 4
```

The Makefile also supports an existing MOOSE checkout through `MOOSE_DIR`.
Build native libraries at their final location; moving an existing macOS build
can require repairing its dynamic-library paths. Rebuilding from Git avoids
shipping host-specific build products. Tested inputs and Python verification
scripts are included; these material tests use Python's standard library.
