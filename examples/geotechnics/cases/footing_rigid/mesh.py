import gmsh
import sys

gmsh.initialize()
gmsh.model.add("footing_rigid")

# Element sizes (m)
lc = 0.4         # far field
lc_edge = 0.02   # footing edge (stress singularity)
lc_centre = 0.1  # footing centre
lc_wt = 0.2      # water table on the axis

gmsh.model.geo.addPoint(0, 0, 0, lc, 1)            # bottom, axis
gmsh.model.geo.addPoint(5, 0, 0, 0.5, 2)           # bottom right
gmsh.model.geo.addPoint(5, 4, 0, lc, 3)            # top right
gmsh.model.geo.addPoint(1, 4, 0, lc_edge, 4)       # footing edge
gmsh.model.geo.addPoint(0, 4, 0, lc_centre, 5)     # footing centre
gmsh.model.geo.addPoint(0, 2, 0, lc_wt, 6)         # water table, axis
gmsh.model.geo.addPoint(5, 2, 0, lc, 7)            # water table, right

gmsh.model.geo.addLine(1, 2, 1)   # bottom
gmsh.model.geo.addLine(2, 7, 2)   # right, below the water table
gmsh.model.geo.addLine(7, 3, 3)   # right, above the water table
gmsh.model.geo.addLine(3, 4, 4)   # free surface
gmsh.model.geo.addLine(4, 5, 5)   # footing
gmsh.model.geo.addLine(5, 6, 6)   # axis, above the water table
gmsh.model.geo.addLine(6, 1, 7)   # axis, below the water table
gmsh.model.geo.addLine(6, 7, 8)   # water table

gmsh.model.geo.addCurveLoop([1, 2, -8, 7], 1)
gmsh.model.geo.addCurveLoop([8, 3, 4, 5, 6], 2)

gmsh.model.geo.addPlaneSurface([1], 1)
gmsh.model.geo.addPlaneSurface([2], 2)
gmsh.model.geo.synchronize()

# Creation of boundaries (MOOSE sidesets)
gmsh.model.addPhysicalGroup(1, [1], name="bottom")
gmsh.model.addPhysicalGroup(1, [6, 7], name="left")
gmsh.model.addPhysicalGroup(1, [2, 3], name="right")
gmsh.model.addPhysicalGroup(1, [4], name="top")
gmsh.model.addPhysicalGroup(1, [5], name="footing")

# Creation of regions (MOOSE blocks)
gmsh.model.addPhysicalGroup(2, [1, 2], name="sand")

gmsh.model.mesh.generate(2)
gmsh.model.mesh.optimize('Laplace2D')
gmsh.model.mesh.setOrder(2)                       # quadratic triangles (TRI6) for MOOSE
gmsh.option.setNumber("Mesh.MshFileVersion", 2.2) 
gmsh.write("mesh.msh")
if '-nopopup' not in sys.argv:
      gmsh.fltk.run()

gmsh.finalize()
