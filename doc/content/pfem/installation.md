# PFEM installation and use

The [PFEM examples](pfem/index.md) need, in addition to Redback, a version of gmsh that has the
alpha shape function, and a few Python packages. This page explains how to install them and how
to run the [soil column](pfem/column_collapse.md) example.

## Requirements

- A compiled Redback executable, `redback-opt` at the root of the repository, built as described
  in the installation guide of the repository (`docs/installation.md`).
- gmsh, from its `alphashapes` branch, with its Python API (below).
- Python 3 with `numpy`, `pandas` and `scipy`, which are used by the module
  `scripts/pfem/`.
- Optional: MPI, if the MOOSE steps are run in parallel, and [ParaView](https://www.paraview.org)
  to look at the results.

## gmsh with the alpha shape function

The function `gmsh.model.mesh.computeAlphaShape` of gmsh [!citep](geuzaine2009gmsh), which
implements the alpha shape and Delaunay refinement of [!citet](leyssens2024delaunay), is developed
in the branch `alphashapes` of the gmsh repository, which has to be compiled from the source.

Install the tools for the build first: a C++ compiler, `cmake`, and the BLAS and LAPACK
libraries. These packages should already be installed with your MOOSE conda environment. 
The configuration that was used to run the examples also has OpenCASCADE (for the CAD
kernel) and FLTK (for the graphical interface); the examples only use the built-in geometry
kernel and discrete entities of gmsh. 

Clone the repository and check out the branch:

```bash
cd ~
git clone https://gitlab.onelab.info/gmsh/gmsh.git
cd gmsh
git checkout alphashapes
```

Configure, compile and install in a directory of your own. The Python API needs the dynamic
library, hence `ENABLE_BUILD_DYNAMIC`:

```bash
mkdir build-alphashapes
cd build-alphashapes
cmake .. -DCMAKE_BUILD_TYPE=Release \
         -DENABLE_BUILD_DYNAMIC=ON \
         -DENABLE_OPENMP=ON \
         -DCMAKE_INSTALL_PREFIX=$HOME/opt/gmsh-alphashapes
make -j 4
make install
```

- Replace `4` by the number of processors of your machine.
- `ENABLE_OPENMP=ON` lets gmsh use several threads. `ENABLE_MPI` and `ENABLE_PETSC` are not needed.
- `ENABLE_OCC` and `ENABLE_FLTK` need the OpenCASCADE and FLTK development packages. If they
  are not installed on your machine, set them to `OFF` with `-DENABLE_OCC=OFF -DENABLE_FLTK=OFF`;
  the examples do not use them.

The installation contains the Python module `gmsh.py` and the library `libgmsh.so` in
`$HOME/opt/gmsh-alphashapes/lib`. Make the module visible to Python, in the shell that runs the
examples or in your `~/.bashrc`:

```bash
export PYTHONPATH=$HOME/opt/gmsh-alphashapes/lib:$PYTHONPATH
```

Check that the function is available:

```bash
python -c "import gmsh; print(gmsh.__version__, hasattr(gmsh.model.mesh, 'computeAlphaShape'))"
```

It must print the version, followed by `True`. A version of gmsh without the function, for
example a release installed with `pip` or `conda`, gives `False`, or an `AttributeError` when an
example runs. If Python does not find `libgmsh.so`, add `$HOME/opt/gmsh-alphashapes/lib` to
`LD_LIBRARY_PATH` as well.

## Python packages

In the environment from which the examples are run:

```bash
pip install numpy pandas scipy
```

or the equivalent `conda install`. The matplotlib package is only needed to draw your own figures.

## Run the soil column

The Redback executable is searched at `../../../redback-opt`, relative to the example. Another
location is given with the variable `REDBACK_EXECUTABLE`:

```bash
export REDBACK_EXECUTABLE=/path/to/redback-opt
cd examples/PFEM/column_collapse
python run_column_collapse.py
```

The driver prints one line per step, with the number of particles, the number of QPs, and the time
of the step. It writes:

- `output/step_NNNN.e`: the Exodus file of each step, with the final configuration of the step;
- `work/`: the files of the current step only, overwritten at each step, i.e. the mesh `pfem.msh`,
  the sampled CSV files, the transfer files `state.csv` and `kinematics.csv`, and the MOOSE log
  `moose.log`.

To look at the collapse, open the files `output/step_*.e` in ParaView as a time series: the
mesh of each file is the configuration at the end of its step, and `mc_int` and the plastic
strains show where the soil has failed.


!bibtex bibliography
