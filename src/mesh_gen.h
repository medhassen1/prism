#pragma once
#include "mesh_data.h"

namespace prism {

/// Unit-radius sphere built by subdividing an icosahedron. `subdivisions` of 0 gives
/// 20 triangles and each level quadruples that. Normals point outward and UVs use a
/// longitude/latitude mapping with the seam vertices duplicated so no face wraps.
/// Throws std::invalid_argument unless 0 <= subdivisions <= 7.
MeshData make_icosphere(int subdivisions);

/// Torus around the Y axis centred on the origin. `major` is the distance from the
/// centre to the middle of the tube and `minor` is the tube radius.
/// Throws std::invalid_argument for non-positive radii or fewer than 3 segments.
MeshData make_torus(double major, double minor, int major_segments, int minor_segments);

/// Square grid in the XZ plane, centred on the origin, facing +Y, optionally displaced by
/// y = amplitude * sin(frequency * x) * cos(frequency * z). `cells` is the number of
/// quads along each side. Throws std::invalid_argument if cells < 1 or size <= 0.
MeshData make_grid(int cells, double size, double wave_amplitude = 0, double wave_frequency = 1);

/// Flip triangles whose geometric normal disagrees with the average of their vertex normals.
void orient_to_normals(MeshData& mesh);

}  // namespace prism
