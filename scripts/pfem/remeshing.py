"""Alpha-shape remeshing of a PFEM particle cloud with the gmsh alphashapes branch."""

import gmsh
import numpy as np


class AlphaShapeMesh:
    """
    Particle cloud meshed by gmsh alpha shapes inside a background model.

    The background model holds the rigid boundaries of the problem as physical curves
    (e.g. "bottom"). After each remeshing, mesh edges lying on those curves are classified
    onto them, so the boundary names can be used in MOOSE input files. The volume is the
    subdomain "pfem_volume" and the remaining boundary edges form the sideset "free_surface".

    gmsh uses the mesh of the background model to build the alpha-shape boundary, so the
    background is meshed with the target size, i.e. at the particle spacing.
    """

    def __init__(self, coords, build_background, alpha, size, boundary_tolerance,
                 background_model="background"):
        """
        coords: (n, 3) array of initial particle positions.
        build_background: callable building the background geometry in the current gmsh model,
          with one named physical curve per rigid boundary. It must not call gmsh.initialize().
        alpha: alpha-shape parameter, relative to the target size. Elements whose circumradius
          exceeds alpha times the local target size are removed.
        size: target mesh size, used by the alpha criterion. Either a number or a gmsh MathEval
          expression of x, y and z. The alpha shape does not add particles where the size is
          smaller than their spacing, it removes the elements there: the initial particles must
          already have the target spacing.
        boundary_tolerance: distance, added to the displacement, within which move_nodes looks
          for the rigid boundary onto which a boundary particle is projected. A small fraction
          of the smallest mesh size, e.g. 1 %.
        """
        self.alpha = alpha
        self.boundary_tolerance = boundary_tolerance
        self._size = str(size)
        self._background = background_model
        groups = self._build_background(build_background)

        gmsh.model.add("pfem")
        for dim, name, tags in groups:
            for tag in tags:
                gmsh.model.addDiscreteEntity(dim, tag)
            gmsh.model.addPhysicalGroup(dim, tags, name=name)
        self._groups = groups
        self._boundary = gmsh.model.addDiscreteEntity(1)
        self._volume = gmsh.model.addDiscreteEntity(2)
        gmsh.model.addPhysicalGroup(1, [self._boundary], name="free_surface")
        gmsh.model.addPhysicalGroup(2, [self._volume], name="pfem_volume")

        self._size_field = gmsh.model.mesh.field.add("MathEval")
        gmsh.model.mesh.field.setString(self._size_field, "F", self._size)

        gmsh.model.mesh.addNodes(2, self._volume, [], np.asarray(coords, dtype=float).ravel())

    def set_background(self, build_background):
        """
        Rebuild the background model, e.g. after a rigid boundary moved. The new geometry must
        have the same named physical curves, made of the same curve tags.
        """
        gmsh.model.setCurrent(self._background)
        gmsh.model.remove()
        if self._build_background(build_background) != self._groups:
            raise RuntimeError("the rebuilt background changed its named boundaries")

    def remesh(self, mesh_file):
        """Triangulate the current particle positions, write the mesh, and return (tags, coords)."""
        gmsh.model.setCurrent("pfem")
        gmsh.model.mesh.computeAlphaShape(
            2,
            self._volume,
            self._boundary,
            self._background,
            self.alpha,
            self._size_field,
            self._size_field,
            usePreviousMesh=False,
        )
        gmsh.write(mesh_file)
        return self.nodes()

    def nodes(self):
        """Tags and (n, 3) coordinates of all particles."""
        tags, coords, _ = gmsh.model.mesh.getNodes(2, -1, includeBoundary=True)
        return tags, coords.reshape(-1, 3)

    def move_nodes(self, tags, displacements):
        """
        Move the particles with the given tags by (n, 3) displacements, against the current
        background model: rebuild it first with set_background if a rigid boundary moved.

        A particle on a rigid boundary is projected onto the nearest edge of the background
        mesh, so that it stays on the boundary. Any other particle whose displacement crosses
        a rigid boundary is stopped where it crosses it, so that no particle enters a rigid body.
        """
        gmsh.model.setCurrent("pfem")
        gmsh.model.mesh.advectMeshNodes(
            2,
            self._volume,
            self._boundary,
            self._background,
            tags,
            np.asarray(displacements, dtype=float).ravel(),
            boundaryTolerance=self.boundary_tolerance,
        )

    def _build_background(self, build_background):
        """Build and mesh the background model; return its named curves as (dim, name, tags)."""
        gmsh.model.add(self._background)
        build_background()
        gmsh.model.geo.synchronize()
        self._mesh_background()
        return [
            (dim, gmsh.model.getPhysicalName(dim, tag), list(gmsh.model.getEntitiesForPhysicalGroup(dim, tag)))
            for dim, tag in gmsh.model.getPhysicalGroups(dim=1)
        ]

    def _mesh_background(self):
        """Mesh the current (background) model with the target size only."""
        gmsh.model.mesh.clear()
        field = gmsh.model.mesh.field.add("MathEval")
        gmsh.model.mesh.field.setString(field, "F", self._size)
        gmsh.model.mesh.field.setAsBackgroundMesh(field)
        options = ("Mesh.MeshSizeFromPoints", "Mesh.MeshSizeFromCurvature", "Mesh.MeshSizeExtendFromBoundary")
        saved = {option: gmsh.option.getNumber(option) for option in options}
        for option in options:
            gmsh.option.setNumber(option, 0)
        gmsh.model.mesh.generate(2)
        for option, value in saved.items():
            gmsh.option.setNumber(option, value)
        gmsh.model.mesh.field.remove(field)
