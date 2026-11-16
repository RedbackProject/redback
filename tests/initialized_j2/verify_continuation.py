"""Compare imported J2 histories with uninterrupted MOOSE plasticity."""
import csv
import math
from pathlib import Path
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parent
EXECUTABLE = Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else ROOT.parents[1] / 'redback-opt'
COMPONENTS = ((0, 0), (1, 1), (2, 2), (0, 1), (0, 2), (1, 2))


def run(directory, name, arguments):
    output = directory / name
    command = [str(EXECUTABLE), '-i', str(ROOT / 'continuation.i'),
               f'Outputs/file_base={output}', *arguments]
    result = subprocess.run(command, text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    if result.returncode:
        raise RuntimeError(f'{name} failed:\n{result.stdout}')
    with output.with_suffix('.csv').open() as stream:
        return [{key: float(value) for key, value in row.items()}
                for row in csv.DictReader(stream)]


def compare(reference, actual):
    by_time = {row['time']: row for row in reference}
    for row in actual:
        expected = by_time[row['time']]
        for key, value in row.items():
            # Allow roundoff in local return mapping and the global Newton solve.
            if not math.isclose(value, expected[key], rel_tol=2e-7, abs_tol=2e-9):
                raise AssertionError(f't={row["time"]}, {key}: {value} != {expected[key]}')


def tensor(row, property_name):
    values = {(i, j): row[f'{property_name}_{i}{j}'] for i, j in COMPONENTS}
    return ' '.join(format(values[(min(i, j), max(i, j))], '.17g')
                    for i in range(3) for j in range(3))


with tempfile.TemporaryDirectory(prefix='redback-j2-') as temporary:
    directory = Path(temporary)
    for mode in ('perfect', 'hardening'):
        hardening = [] if mode == 'perfect' else [
            'UserObjects/strength/type=SolidMechanicsHardeningExponential',
            'UserObjects/strength/value_0=.1', 'UserObjects/strength/value_residual=.2',
            'UserObjects/strength/rate=100']
        reference = run(directory, mode + '_reference', [
            'Materials/stress/type=ComputeMultiPlasticityStress',
            'Materials/strain/type=ComputeIncrementalStrain', *hardening])
        zero = run(directory, mode + '_zero', hardening)
        compare(reference, zero)
        for start in (2, 5):
            state = next(row for row in reference if row['time'] == start)
            if state['eqv'] <= 0:
                raise AssertionError('Test must import a plastically loaded state')
            if start == 5:
                norm = math.sqrt(2 / 3 * sum(
                    (1 if i == j else 2) * state[f'plastic_strain_{i}{j}'] ** 2
                    for i, j in COMPONENTS))
                if state['eqv'] <= norm + 1e-5:
                    raise AssertionError('Reverse loading must distinguish accumulated from tensor strain')
            imported = run(directory, f'{mode}_import_{start}', [
                *hardening, f'Executioner/start_time={start}',
                f'Functions/initial_x/expression={state["total_strain_00"]:.17g}*(x+0.4*y)',
                'Materials/stress/initial_stress=' + tensor(state, 'stress'),
                'Materials/stress/initial_elastic_strain=' + tensor(state, 'elastic_strain'),
                'Materials/stress/initial_plastic_strain=' + tensor(state, 'plastic_strain'),
                f'Materials/stress/initial_eqv_plastic_strain={state["eqv"]:.17g}',
                'Materials/strain/initial_total_strain=' + tensor(state, 'total_strain')])
            compare(reference, imported)
            reset = run(directory, f'{mode}_reset_{start}', [
                *hardening, f'Executioner/start_time={start}',
                'Materials/strain/reset_reference=true',
                f'Functions/loading/expression=(h-({state["total_strain_00"]:.17g}))*(x+0.4*y)',
                'Materials/stress/initial_stress=' + tensor(state, 'stress'),
                'Materials/stress/initial_elastic_strain=' + tensor(state, 'elastic_strain'),
                'Materials/stress/initial_plastic_strain=' + tensor(state, 'plastic_strain'),
                f'Materials/stress/initial_eqv_plastic_strain={state["eqv"]:.17g}',
                'Materials/strain/initial_total_strain=' + tensor(state, 'total_strain')])
            compare(reference, reset)
            print(f'{mode}: original and reset-reference imports at t={start} match loading and unloading')
print('Zero initialization and all imported histories passed.')
