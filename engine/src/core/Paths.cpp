#include "webgl3d/core/Paths.h"

#include <fstream>
#include <sstream>
#include <stdexcept>

namespace webgl3d::paths {

std::string ReadTextFile(const std::string& path)
{
    std::ifstream file(path, std::ios::in | std::ios::binary);
    if (!file) {
        throw std::runtime_error("Nu pot deschide fisierul: " + path);
    }
    std::ostringstream content;
    content << file.rdbuf();
    return content.str();
}

} // namespace webgl3d::paths
