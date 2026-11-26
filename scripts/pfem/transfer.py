"""Transfer of the solution between two consecutive PFEM meshes through CSV files."""

import numpy as np
import pandas as pd
from scipy.spatial import cKDTree

# PropertyReadFile reads Moose::dim = 3 coordinates at the start of each row, so the first
# transferred quantity is in column 3
FIRST_DATA_COLUMN = 3


def last_sample(file_base, sampler):
    """
    Read the CSV written by a VectorPostprocessor at the end of a MOOSE run, through the link
    created by a CSV output with execute_on = final and create_final_symlink = true.
    """
    return pd.read_csv(f"{file_base}_{sampler}_FINAL.csv")


def write_property_file(path, sample, variables):
    """
    Write the rows of a sample at their displaced positions, in the layout read by
    PropertyReadFile with read_type = voronoi.

    Variables missing from the sample (e.g. velocities after a quasi-static step) are written as
    zeros. Returns the number of rows and the column of each variable.
    """
    data = np.zeros((len(sample), FIRST_DATA_COLUMN + len(variables)))
    data[:, 0] = sample["x"] + sample["disp_x"]
    data[:, 1] = sample["y"] + sample["disp_y"]
    columns = {}
    for column, variable in enumerate(variables, start=FIRST_DATA_COLUMN):
        if variable in sample:
            data[:, column] = sample[variable]
        columns[variable] = column
    np.savetxt(path, data, delimiter=",")
    return len(data), columns


def nodal_displacements(node_coords, nodal_sample):
    """
    (n, 3) displacement of each particle, matched to the MOOSE nodes by reference position.

    node_coords: (n, 3) particle positions on the mesh MOOSE was run on.
    nodal_sample: NodalValueSampler output with x, y, disp_x, disp_y.
    """
    reference = nodal_sample[["x", "y"]].to_numpy()
    distance, index = cKDTree(reference).query(node_coords[:, :2])
    # The particles are the mesh nodes, so every match is exact up to the precision of the CSV
    # output (14 significant digits by default); 1e-10 of the mesh extent leaves a wide margin
    extent = np.ptp(reference, axis=0).max()
    if distance.max() > 1e-10 * extent:
        raise RuntimeError("particles do not match the nodes of the MOOSE mesh")
    displacements = np.zeros((len(node_coords), 3))
    displacements[:, 0] = nodal_sample["disp_x"].to_numpy()[index]
    displacements[:, 1] = nodal_sample["disp_y"].to_numpy()[index]
    return displacements


def property_file_overrides(user_object, path, n_rows, columns):
    """
    Command-line overrides pointing a PropertyReadFile (read_type = voronoi), and the
    <variable>_fcn PiecewiseConstantFromCSV functions reading from it, to a file written by
    write_property_file.
    """
    overrides = {
        f"UserObjects/{user_object}/prop_file_name": path,
        f"UserObjects/{user_object}/nprop": FIRST_DATA_COLUMN + len(columns),
        f"UserObjects/{user_object}/nvoronoi": n_rows,
    }
    for variable, column in columns.items():
        overrides[f"Functions/{variable}_fcn/column_number"] = column
    return overrides
