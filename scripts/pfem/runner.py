"""Running a MOOSE application on one PFEM mesh."""

import subprocess


def override(path, value):
    """Format one command-line override, e.g. 'Executioner/dt=0.01'."""
    if isinstance(value, (list, tuple)):
        value = " ".join(str(v) for v in value)
    value = str(value)
    return f"{path}='{value}'" if " " in value else f"{path}={value}"


def run_moose(executable, input_file, overrides=None, mpi_processes=1, threads=1, log_file=None):
    """
    Run a MOOSE application and raise if it fails.

    overrides: dict mapping input parameter paths to values, passed on the command line so that
      the input files never need to be generated or edited.
    """
    command = [] if mpi_processes == 1 else ["mpiexec", "-n", str(mpi_processes)]
    command += [executable, "-i", input_file, f"--n-threads={threads}"]
    command += [override(path, value) for path, value in (overrides or {}).items()]
    with open(log_file or "/dev/null", "w") as log:
        result = subprocess.run(command, stdout=log, stderr=subprocess.STDOUT)
    if result.returncode != 0:
        raise RuntimeError(f"'{' '.join(command)}' failed, see {log_file}")
