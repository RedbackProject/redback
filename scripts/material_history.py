#!/usr/bin/env python3
"""Prepare exact-element MOOSE history imports from a headed CSV.

Input fields: x,y,z; stress_{xx,xy,xz,yy,yz,zz};
elastic_strain_{...}; total_strain_{...}; plastic_strain_{...} for plastic models;
internal_0,... in plastic_models order; damage and optionally nonlocal_damage.
Stress is EFFECTIVE stress when using RedbackDamageStress. Each row must represent
one element with uniform quadrature-point history (or a deliberately projected
state). This utility does not perform remeshing/projection or reconstruct state.
"""
import argparse
import csv
import math
from pathlib import Path

COMPONENTS = ('xx', 'xy', 'xz', 'yy', 'yz', 'zz')
TENSOR_ORDER = ('xx', 'xy', 'xz', 'xy', 'yy', 'yz', 'xz', 'yz', 'zz')


def prepare(source, output, *, blocks, plastic_models=0, damage=False, nonlocal_damage=False,
            stress_material='stress', strain_material='strain', damage_material='damage',
            nonlocal_material='nonlocal_damage'):
    """Write a headerless table and an input overlay; return the overlay path."""
    if not blocks:
        raise ValueError('At least one block is required for exact element lookup')
    if Path(output).suffix != '.i':
        raise ValueError('Output overlay must have an .i extension')
    if plastic_models < 0:
        raise ValueError('plastic_models must be nonnegative')
    if nonlocal_damage and not damage:
        raise ValueError('Nonlocal damage requires local damage history as well')
    tensors = ['stress', 'elastic_strain', 'total_strain']
    if plastic_models:
        tensors.append('plastic_strain')
    columns = ['x', 'y', 'z'] + [f'{t}_{c}' for t in tensors for c in COMPONENTS]
    columns += [f'internal_{i}' for i in range(plastic_models)]
    if damage:
        columns.append('damage')
    if nonlocal_damage:
        columns.append('nonlocal_damage')
    with Path(source).open(newline='') as stream:
        reader = csv.DictReader(stream)
        missing = set(columns) - set(reader.fieldnames or [])
        if missing:
            raise ValueError('Missing required history: ' + ', '.join(sorted(missing)))
        rows = [[float(row[c]) for c in columns] for row in reader]
    if not rows or any(not math.isfinite(v) for row in rows for v in row):
        raise ValueError('History must contain finite rows')
    if len({tuple(row[:3]) for row in rows}) != len(rows):
        raise ValueError('Duplicate element centroids')
    for c in ('damage', 'nonlocal_damage'):
        if c in columns and any(not 0 <= row[columns.index(c)] <= 1 for row in rows):
            raise ValueError(c + ' must be in [0,1]')
    # Names are emitted as HIT identifiers, never shell commands.
    names = [stress_material, strain_material, damage_material, nonlocal_material]
    if any(not name or any(c not in 'abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_' for c in name)
           for name in names):
        raise ValueError('Material names must be simple HIT identifiers')
    output = Path(output).resolve()
    if "'" in str(output) or any("'" in block or '\n' in block for block in blocks):
        raise ValueError('Paths and block names cannot contain quotes or newlines')
    output.parent.mkdir(parents=True, exist_ok=True)
    table = output.with_suffix('.csv')
    if table == Path(source).resolve():
        raise ValueError('Output table must differ from the source CSV')
    with table.open('w', newline='') as stream:
        csv.writer(stream).writerows([[format(v, '.17g') for v in row] for row in rows])
    text = ['# Merge after the base input: redback-opt -i model.i history.i',
            '# Restore compatible displacement ICs, or explicitly reset the reference mesh.',
            '[UserObjects]', '  [imported_material_history]',
            '    type = IndexedPropertyReadFile', f"    prop_file_name = '{table}'",
            f'    nprop = {len(columns)}', f'    nvoronoi = {len(rows)}',
            '    read_type = voronoi', f"    element_blocks = '{' '.join(blocks)}'", '  []', '[]',
            '[Functions]']
    for i, c in enumerate(columns[3:], 3):
        text += [f'  [history_{c}]', '    type = IndexedPiecewiseConstantFromCSV',
                 '    read_type = voronoi', '    read_prop_user_object = imported_material_history',
                 f'    column_number = {i}', '  []']
    text += ['[]', '[Materials]', f'  [{stress_material}]']
    for t in tensors:
        if t != 'total_strain':
            text += [f"    initial_{t} = '" + ' '.join(f'history_{t}_{c}' for c in TENSOR_ORDER) + "'"]
    if plastic_models:
        text += ["    initial_internal_parameters = '" +
                 ' '.join(f'history_internal_{i}' for i in range(plastic_models)) + "'"]
    text += ['  []', f'  [{strain_material}]', "    initial_total_strain = '" +
             ' '.join(f'history_total_strain_{c}' for c in TENSOR_ORDER) + "'", '  []']
    if damage:
        text += [f'  [{damage_material}]', '    initial_damage = history_damage', '  []']
    if nonlocal_damage:
        text += [f'  [{nonlocal_material}]', '    initial_damage = history_nonlocal_damage', '  []']
    text += ['[]', '']
    output.write_text('\n'.join(text))
    return output


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source', type=Path)
    parser.add_argument('output', type=Path)
    parser.add_argument('--blocks', nargs='+', required=True)
    parser.add_argument('--plastic-models', type=int, default=0)
    parser.add_argument('--damage', action='store_true')
    parser.add_argument('--nonlocal-damage', action='store_true')
    for name, default in [('stress-material', 'stress'), ('strain-material', 'strain'),
                          ('damage-material', 'damage'), ('nonlocal-material', 'nonlocal_damage')]:
        parser.add_argument('--' + name, default=default)
    args = vars(parser.parse_args())
    print(prepare(**args))
