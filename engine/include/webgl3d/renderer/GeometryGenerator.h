#pragma once

#include "webgl3d/renderer/Mesh.h"

namespace webgl3d::geometry {

// Toate functiile intorc MeshData (pe CPU). Pentru desenare: Mesh mesh(geometry::Box());

// Cutie centrata in origine, cu normale si coordonate de textura pe fiecare fata (24 de varfuri).
MeshData Box(float width = 1.0f, float height = 1.0f, float depth = 1.0f);

// Sfera UV centrata in origine.
MeshData Sphere(float radius = 0.5f, unsigned int slices = 32, unsigned int stacks = 16);

// Grila in planul XZ, centrata in origine, cu m x n celule. Baza pentru teren si apa.
MeshData Grid(float width, float depth, unsigned int columns, unsigned int rows);

// Patrat in planul XY de la (-1,-1) la (1,1): pentru post-procesare si billboard-uri.
MeshData Quad();

// Cub de 36 de varfuri doar cu pozitii, pentru skybox (fetele spre interior).
MeshData SkyboxCube();

} // namespace webgl3d::geometry
