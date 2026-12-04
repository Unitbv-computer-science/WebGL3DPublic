#include "webgl3d/scene/Camera.h"

#include "webgl3d/core/Input.h"

#include <GLFW/glfw3.h>
#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>

namespace webgl3d {

Camera::Camera(glm::vec3 pos, float yawDegrees, float pitchDegrees)
    : position(pos), yaw(yawDegrees), pitch(pitchDegrees),
      initialPosition(pos), initialYaw(yawDegrees), initialPitch(pitchDegrees)
{
    UpdateVectors();
}

glm::mat4 Camera::ViewMatrix() const
{
    return glm::lookAt(position, position + forward, up);
}

glm::mat4 Camera::ProjectionMatrix(float aspectRatio) const
{
    if (projection == Projection::Orthographic) {
        const float h = orthoHeight * 0.5f;
        const float w = h * aspectRatio;
        return glm::ortho(-w, w, -h, h, nearPlane, farPlane);
    }
    return glm::perspective(glm::radians(fovDegrees), aspectRatio, nearPlane, farPlane);
}

void Camera::LookAt(const glm::vec3& target)
{
    const glm::vec3 dir = glm::normalize(target - position);
    pitch = glm::degrees(std::asin(std::clamp(dir.y, -1.0f, 1.0f)));
    yaw = glm::degrees(std::atan2(dir.z, dir.x));
    UpdateVectors();
}

void Camera::Rotate(float deltaYaw, float deltaPitch)
{
    yaw += deltaYaw;
    pitch = std::clamp(pitch + deltaPitch, -89.0f, 89.0f);
    UpdateVectors();
}

void Camera::Reset()
{
    position = initialPosition;
    yaw = initialYaw;
    pitch = initialPitch;
    UpdateVectors();
}

void Camera::UpdateVectors()
{
    const float y = glm::radians(yaw);
    const float p = glm::radians(pitch);
    forward = glm::normalize(glm::vec3(std::cos(y) * std::cos(p), std::sin(p), std::sin(y) * std::cos(p)));
    right = glm::normalize(glm::cross(forward, worldUp));
    up = glm::normalize(glm::cross(right, forward));
}

void CameraController::Update(const Input& input, float deltaTime)
{
    if (!input.GuiWantsKeyboard()) {
        float speed = moveSpeed * deltaTime;
        if (input.IsKeyDown(GLFW_KEY_LEFT_SHIFT)) {
            speed *= fastMultiplier;
        }
        glm::vec3 pos = camera->Position();
        if (input.IsKeyDown(GLFW_KEY_W)) pos += camera->Forward() * speed;
        if (input.IsKeyDown(GLFW_KEY_S)) pos -= camera->Forward() * speed;
        if (input.IsKeyDown(GLFW_KEY_D)) pos += camera->Right() * speed;
        if (input.IsKeyDown(GLFW_KEY_A)) pos -= camera->Right() * speed;
        if (input.IsKeyDown(GLFW_KEY_E)) pos += glm::vec3(0.0f, 1.0f, 0.0f) * speed;
        if (input.IsKeyDown(GLFW_KEY_Q)) pos -= glm::vec3(0.0f, 1.0f, 0.0f) * speed;
        camera->SetPosition(pos);

        if (input.WasKeyPressed(GLFW_KEY_R)) {
            camera->Reset();
        }
    }

    if (!input.GuiWantsMouse()) {
        if (input.IsMouseDown(GLFW_MOUSE_BUTTON_RIGHT)) {
            const glm::vec2 d = input.MouseDelta() * mouseSensitivity;
            // Ecranul are axa Y in jos, deci miscarea in sus a mouse-ului creste pitch-ul.
            camera->Rotate(d.x, -d.y);
        }
        const float scroll = input.ScrollDelta().y;
        if (scroll != 0.0f) {
            camera->fovDegrees = std::clamp(camera->fovDegrees - scroll * 2.0f, 10.0f, 90.0f);
        }
    }
}

} // namespace webgl3d
