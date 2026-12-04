#pragma once

#include <filesystem>
#include <string>

namespace webgl3d::paths {

// In browser nu exista disc: fisierele sunt impachetate la build (--preload-file) intr-un
// sistem de fisiere virtual. "resources/" ajunge la /resources, iar shaders/ din laborator la /lab/shaders.

// Calea catre un fisier din folderul comun "resources" (texturi, modele, shadere comune).
// Exemplu: webgl3d::paths::Resource("textures/container.jpg")
inline std::string Resource(const std::string& relative)
{
    return (std::filesystem::path(WEBGL3D_RESOURCE_DIR) / relative).string();
}

#ifdef WEBGL3D_LAB_DIR
// Calea catre un fisier din folderul laboratorului curent.
// Exemplu: webgl3d::paths::Lab("shaders/triangle.vert")
inline std::string Lab(const std::string& relative)
{
    return (std::filesystem::path(WEBGL3D_LAB_DIR) / relative).string();
}
#endif

// Citeste un fisier text intreg. Arunca std::runtime_error daca nu exista.
std::string ReadTextFile(const std::string& path);

} // namespace webgl3d::paths
