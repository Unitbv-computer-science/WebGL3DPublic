#include "webgl3d/webgpu/Utils.h"

namespace webgl3d::webgpu {

glm::mat4 DepthZeroToOne()
{
    // z' = 0.5 * z + 0.5 * w  (matricea este pe coloane, ca in GLSL)
    glm::mat4 m(1.0f);
    m[2][2] = 0.5f;
    m[3][2] = 0.5f;
    return m;
}

std::string ToString(wgpu::StringView view)
{
    if (!view.data) {
        return {};
    }
    if (view.length == wgpu::kStrlen) {
        return std::string(view.data);
    }
    return std::string(view.data, view.length);
}

} // namespace webgl3d::webgpu
