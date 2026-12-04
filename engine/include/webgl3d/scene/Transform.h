#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>

namespace webgl3d {

// Pozitia, rotatia si scalarea unui obiect. Matrix() = T * R * S
// (intai scalam, apoi rotim, apoi translatam - vezi cursul 3).
struct Transform {
    glm::vec3 position{0.0f};
    glm::quat rotation{1.0f, 0.0f, 0.0f, 0.0f};
    glm::vec3 scale{1.0f};

    glm::mat4 Matrix() const
    {
        glm::mat4 m = glm::translate(glm::mat4(1.0f), position);
        m *= glm::mat4_cast(rotation);
        return glm::scale(m, scale);
    }

    // Seteaza rotatia din unghiuri Euler in grade (pitch = X, yaw = Y, roll = Z).
    void SetEulerDegrees(const glm::vec3& degrees) { rotation = glm::quat(glm::radians(degrees)); }

    // Matricea pentru normale: inversa transpusei partii 3x3 (corecta si la scalare neuniforma).
    static glm::mat3 NormalMatrix(const glm::mat4& model) { return glm::transpose(glm::inverse(glm::mat3(model))); }
};

} // namespace webgl3d
