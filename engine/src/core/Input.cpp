#include "webgl3d/core/Input.h"

#include <GLFW/glfw3.h>

#include <unordered_map>

namespace webgl3d {

namespace {
// Fereastra -> obiectul Input atasat (Application sau WebGPUApplication pastreaza user pointer-ul GLFW).
std::unordered_map<GLFWwindow*, Input*>& AttachedInputs()
{
    static std::unordered_map<GLFWwindow*, Input*> inputs;
    return inputs;
}

Input* InputFrom(GLFWwindow* window)
{
    auto& inputs = AttachedInputs();
    auto it = inputs.find(window);
    return it != inputs.end() ? it->second : nullptr;
}
} // namespace

bool Input::IsKeyDown(int key) const
{
    return key >= 0 && key < kKeyCount && keys[key];
}

bool Input::WasKeyPressed(int key) const
{
    return key >= 0 && key < kKeyCount && keys[key] && !keysPrev[key];
}

bool Input::WasKeyReleased(int key) const
{
    return key >= 0 && key < kKeyCount && !keys[key] && keysPrev[key];
}

bool Input::IsMouseDown(int button) const
{
    return button >= 0 && button < kButtonCount && buttons[button];
}

bool Input::WasMousePressed(int button) const
{
    return button >= 0 && button < kButtonCount && buttons[button] && !buttonsPrev[button];
}

void Input::Attach(GLFWwindow* window)
{
    AttachedInputs()[window] = this;
    glfwSetKeyCallback(window, KeyCallback);
    glfwSetMouseButtonCallback(window, MouseButtonCallback);
    glfwSetCursorPosCallback(window, CursorCallback);
    glfwSetScrollCallback(window, ScrollCallback);

    double x = 0.0;
    double y = 0.0;
    glfwGetCursorPos(window, &x, &y);
    mousePos = lastMousePos = glm::vec2(static_cast<float>(x), static_cast<float>(y));
}

void Input::AfterPollEvents()
{
    // Apelata imediat dupa glfwPollEvents: calculeaza deplasarile din acest cadru.
    mouseDelta = mousePos - lastMousePos;
    lastMousePos = mousePos;
    scrollDelta = scrollAccum;
    scrollAccum = glm::vec2(0.0f);
}

void Input::EndFrame()
{
    // Apelata la sfarsitul cadrului: starea curenta devine starea anterioara.
    keysPrev = keys;
    buttonsPrev = buttons;
}

void Input::KeyCallback(GLFWwindow* window, int key, int /*scancode*/, int action, int /*mods*/)
{
    Input* input = InputFrom(window);
    if (!input || key < 0 || key >= kKeyCount) {
        return;
    }
    if (action == GLFW_PRESS) {
        input->keys[key] = true;
    } else if (action == GLFW_RELEASE) {
        input->keys[key] = false;
    }
}

void Input::MouseButtonCallback(GLFWwindow* window, int button, int action, int /*mods*/)
{
    Input* input = InputFrom(window);
    if (!input || button < 0 || button >= kButtonCount) {
        return;
    }
    input->buttons[button] = (action == GLFW_PRESS);
}

void Input::CursorCallback(GLFWwindow* window, double x, double y)
{
    Input* input = InputFrom(window);
    if (!input) {
        return;
    }
    input->mousePos = glm::vec2(static_cast<float>(x), static_cast<float>(y));
    if (input->firstMouse) {
        input->lastMousePos = input->mousePos;
        input->firstMouse = false;
    }
}

void Input::ScrollCallback(GLFWwindow* window, double dx, double dy)
{
    Input* input = InputFrom(window);
    if (!input) {
        return;
    }
    input->scrollAccum += glm::vec2(static_cast<float>(dx), static_cast<float>(dy));
}

} // namespace webgl3d
