#pragma once

#include <glm/glm.hpp>

namespace webgl3d {

class Input;

// Camera cu unghiuri Euler (yaw, pitch), ca in cursul 5.
//   yaw   = rotatia in jurul axei OY (-90 de grade inseamna privire spre -Z)
//   pitch = rotatia in jurul axei OX, limitata la [-89, 89] de grade
class Camera {
public:
    enum class Projection { Perspective, Orthographic };

    explicit Camera(glm::vec3 position = {0.0f, 0.0f, 3.0f}, float yawDegrees = -90.0f, float pitchDegrees = 0.0f);

    glm::mat4 ViewMatrix() const;
    glm::mat4 ProjectionMatrix(float aspectRatio) const;

    void SetPosition(const glm::vec3& p) { position = p; }
    // Orienteaza camera spre un punct.
    void LookAt(const glm::vec3& target);
    // Adauga unghiuri (grade) si recalculeaza axele camerei.
    void Rotate(float deltaYaw, float deltaPitch);
    // Revine la pozitia si orientarea date in constructor.
    void Reset();

    const glm::vec3& Position() const { return position; }
    const glm::vec3& Forward() const { return forward; }
    const glm::vec3& Right() const { return right; }
    const glm::vec3& Up() const { return up; }
    float Yaw() const { return yaw; }
    float Pitch() const { return pitch; }

    float fovDegrees = 45.0f;
    float nearPlane = 0.1f;
    float farPlane = 500.0f;
    float orthoHeight = 10.0f; // inaltimea volumului vizibil in proiectia ortografica
    Projection projection = Projection::Perspective;

private:
    void UpdateVectors();

    glm::vec3 position;
    glm::vec3 forward{0.0f, 0.0f, -1.0f};
    glm::vec3 right{1.0f, 0.0f, 0.0f};
    glm::vec3 up{0.0f, 1.0f, 0.0f};
    glm::vec3 worldUp{0.0f, 1.0f, 0.0f};
    float yaw;
    float pitch;

    glm::vec3 initialPosition;
    float initialYaw;
    float initialPitch;
};

// Controleaza o camera in stil "first person":
//   W/A/S/D  inainte/stanga/inapoi/dreapta    Q/E  jos/sus    Shift  mai repede
//   click dreapta tinut + mouse  rotire        rotita  zoom (FOV)    R  resetare
class CameraController {
public:
    explicit CameraController(Camera& camera) : camera(&camera) {}

    void Update(const Input& input, float deltaTime);

    float moveSpeed = 3.0f;          // unitati pe secunda
    float mouseSensitivity = 0.15f;  // grade pe pixel
    float fastMultiplier = 4.0f;

private:
    Camera* camera;
};

} // namespace webgl3d
