"""Numerical continuation of elastic/J2/DP effective state and optional MOOSE damage."""
import csv
import math
from pathlib import Path
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parent
EXE = Path(sys.argv[1]).resolve()
COMPONENTS = ((0, 0), (1, 1), (2, 2), (0, 1), (0, 2), (1, 2))


def run(folder, model, name, args=(), error=None, overlay=None):
    output = folder / name
    result = subprocess.run([str(EXE), '-i', str(ROOT / (model + '.i')),
                             *([str(overlay)] if overlay else []),
                             f'Outputs/file_base={output}', *args],
                            text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    if error:
        assert result.returncode and error in result.stdout, result.stdout
        return
    if result.returncode:
        raise RuntimeError(f'{name}:\n{result.stdout}')
    with output.with_suffix('.csv').open() as stream:
        return [{k: float(v) for k, v in row.items()} for row in csv.DictReader(stream)]


def tensor(row, prop):
    return ' '.join(format(row[f'{prop}_{min(i,j)}{max(i,j)}'], '.17g')
                    for i in range(3) for j in range(3))


def compare(reference, actual):
    by_time = {r['time']: r for r in reference}
    for row in actual:
        for key, value in row.items():
            assert math.isclose(value, by_time[row['time']][key], rel_tol=3e-7, abs_tol=3e-9), (
                row['time'], key, value, by_time[row['time']][key])


with tempfile.TemporaryDirectory(prefix='redback-material-history-') as tmp:
    folder = Path(tmp)
    for model in ('elastic', 'j2', 'drucker_prager'):
        reference = run(folder, model, model + '_reference')
        for row in reference:
            assert math.isclose(row['nominal_xx'], (1-row['damage_index'])*row['stress_00'],
                                rel_tol=1e-8, abs_tol=1e-10)
        assert reference[-1]['damage_index'] > .5
        assert all(b['damage_index'] >= a['damage_index'] for a, b in zip(reference, reference[1:]))
        if model != 'elastic':
            assert max(row['eqv'] for row in reference) > 0
        if model == 'drucker_prager':
            assert max(abs(sum(row[f'plastic_strain_{i}{i}'] for i in range(3)))
                       for row in reference) > 1e-6
        for start in (2, 5):
            state = next(row for row in reference if row['time'] == start)
            args = [f'Executioner/start_time={start}',
                    f'Materials/damage/initial_damage={state["damage_index"]:.17g}',
                    'Materials/stress/initial_stress=' + tensor(state, 'stress'),
                    'Materials/stress/initial_elastic_strain=' + tensor(state, 'elastic_strain'),
                    'Materials/strain/initial_total_strain=' + tensor(state, 'total_strain')]
            if model != 'elastic':
                args += ['Materials/stress/initial_plastic_strain=' + tensor(state, 'plastic_strain'),
                         f'Materials/stress/initial_internal_parameters={state["eqv"]:.17g}']
            original = run(folder, model, f'{model}_original_{start}', args + [
                f'Functions/initial_x/expression={state["total_strain_00"]:.17g}*(x+0.4*y)'])
            compare(reference, original)
            reset = run(folder, model, f'{model}_reset_{start}', args + [
                'Materials/strain/reset_reference=true',
                f'Functions/loading/expression=(h-({state["total_strain_00"]:.17g}))*(x+0.4*y)'])
            compare(reference, reset)
        sys.path.insert(0, str(ROOT.parents[1] / 'scripts'))
        from material_history import prepare, COMPONENTS as NAMED_COMPONENTS
        state = next(row for row in reference if row['time'] == 2)
        rows = []
        for x in (.25, .75):
            for y in (.25, .75):
                for z in (.25, .75):
                    row = dict(x=x, y=y, z=z, damage=state['damage_index'])
                    for prop in ('stress', 'elastic_strain', 'total_strain', 'plastic_strain'):
                        if model == 'elastic' and prop == 'plastic_strain':
                            continue
                        for component in NAMED_COMPONENTS:
                            i, j = ('xyz'.index(a) for a in component)
                            row[f'{prop}_{component}'] = state[f'{prop}_{i}{j}']
                    if model != 'elastic':
                        row['internal_0'] = state['eqv']
                    rows.append(row)
        source = folder / (model + '_source.csv')
        with source.open('w', newline='') as stream:
            writer = csv.DictWriter(stream, fieldnames=rows[0])
            writer.writeheader()
            writer.writerows(rows)
        overlay = prepare(source, folder/(model+'_history.i'), blocks=['0'],
                          plastic_models=0 if model == 'elastic' else 1, damage=True)
        compare(reference, run(folder, model, model+'_csv', [
            'Executioner/start_time=2', 'Materials/strain/reset_reference=true',
            f'Functions/loading/expression=(h-({state["total_strain_00"]:.17g}))*(x+0.4*y)'],
            overlay=overlay))
        # No damage model is a true pass-through, not a separately calibrated law.
        undamaged = run(folder, model, model+'_undamaged', [
            'Materials/nominal/damage_model=', 'Materials/inactive=damage',
            'AuxKernels/inactive=damage_index'])
        for row in undamaged:
            assert math.isclose(row['nominal_xx'], row['stress_00'], rel_tol=1e-8, abs_tol=1e-10)
        complete_args = ['Mesh/nx=1', 'Mesh/ny=1', 'Mesh/nz=1', 'Materials/damage/initial_damage=1']
        complete = run(folder, model, model+'_complete_damage', complete_args)
        assert all(row['nominal_xx'] == 0 for row in complete)
        state = next(row for row in complete if row['time'] == 2)
        imported_args = complete_args + [
            'Executioner/start_time=2', 'Materials/strain/reset_reference=true',
            f'Functions/loading/expression=(h-({state["total_strain_00"]:.17g}))*(x+0.4*y)',
            'Materials/stress/initial_stress=' + tensor(state, 'stress'),
            'Materials/stress/initial_elastic_strain=' + tensor(state, 'elastic_strain'),
            'Materials/strain/initial_total_strain=' + tensor(state, 'total_strain')]
        if model != 'elastic':
            imported_args += ['Materials/stress/initial_plastic_strain=' + tensor(state, 'plastic_strain'),
                              f'Materials/stress/initial_internal_parameters={state["eqv"]:.17g}']
        compare(complete, run(folder, model, model+'_complete_import', imported_args))
        print(f'{model}: damage, unloading, original/reset reference history passed', flush=True)
    run(folder, 'elastic', 'bad_damage', ['Materials/damage/initial_damage=1.1'], 'Damage must be finite')
    run(folder, 'drucker_prager', 'bad_internal',
        ['Materials/stress/initial_internal_parameters="0 0"'], 'one function per plastic_models')
    run(folder, 'drucker_prager', 'bad_stress',
        ['Materials/stress/initial_stress="10 0 0 0 10 0 0 0 10"'], 'outside a plastic model yield surface')
    model = 'nonlocal_elastic'
    reference = run(folder, model, 'nonlocal_reference')
    final = reference[-1]
    assert math.isclose(final['local_damage_max'], .8, abs_tol=1e-10)
    assert final['local_damage_min'] == 0
    assert math.isclose(final['nonlocal_damage_min'], .4, abs_tol=1e-10)
    assert math.isclose(final['nonlocal_damage_max'], .4, abs_tol=1e-10)
    state = next(row for row in reference if row['time'] == 2)
    rows = []
    for x in (.25, .75):
        row = dict(x=x, y=.5, z=.5, damage=state['local_damage_max'] if x < .5 else 0,
                   nonlocal_damage=state['damage_index'])
        for prop in ('stress', 'elastic_strain', 'total_strain'):
            for component in NAMED_COMPONENTS:
                i, j = ('xyz'.index(a) for a in component)
                row[f'{prop}_{component}'] = state[f'{prop}_{i}{j}']
        rows.append(row)
    source = folder/'nonlocal_source.csv'
    with source.open('w', newline='') as stream:
        writer = csv.DictWriter(stream, fieldnames=rows[0])
        writer.writeheader()
        writer.writerows(rows)
    overlay = prepare(source, folder/'nonlocal_history.i', blocks=['0'],
                      damage=True, nonlocal_damage=True)
    compare(reference, run(folder, model, 'nonlocal_import', [
        'Executioner/start_time=2', 'Materials/strain/reset_reference=true',
        f'Functions/loading/expression=(h-({state["total_strain_00"]:.17g}))*(x+0.4*y)'],
        overlay=overlay))
    print('Nonlocal damage spreads across elements and preserves both histories through CSV import.')
print('All material history checks passed.')
