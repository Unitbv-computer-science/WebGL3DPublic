#pragma once

#include <array>
#include <glm/vec2.hpp>

struct GLFWwindow;

namespace webgl3d {

// Starea tastaturii si a mouse-ului. Se actualizeaza automat de Application.
// Codurile de taste sunt cele din GLFW: GLFW_KEY_W, GLFW_KEY_SPACE, GLFW_MOUSE_BUTTON_RIGHT etc.
class Input {
public:
    // Tasta este tinuta apasata in acest cadru.
    bool IsKeyDown(int key) const;
    // Tasta a fost apasata chiar in acest cadru (o singura data per apasare).
    bool WasKeyPressed(int key) const;
    // Tasta a fost eliberata chiar in acest cadru.
    bool WasKeyReleased(int key) const;

    bool IsMouseDown(int button) const;
    bool WasMousePressed(int button) const;

    glm::vec2 MousePosition() const { return mousePos; }
    // Deplasarea mouse-ului fata de cadrul anterior, in pixeli.
    glm::vec2 MouseDelta() const { return mouseDelta; }
    // Rotita mouse-ului in acest cadru (y > 0 inseamna in sus).
    glm::vec2 ScrollDelta() const { return scrollDelta; }

    // True cand interfata ImGui foloseste mouse-ul / tastatura (camera nu ar trebui sa reactioneze).
    bool GuiWantsMouse() const { return guiWantsMouse; }
    bool GuiWantsKeyboard() const { return guiWantsKeyboard; }

private:
    friend class Application;
    friend class WebGPUApplication;

    void Attach(GLFWwindow* window);
    void AfterPollEvents();
    void EndFrame();

    static void KeyCallback(GLFWwindow* window, int key, int scancode, int action, int mods);
    static void MouseButtonCallback(GLFWwindow* window, int button, int action, int mods);
    static void CursorCallback(GLFWwindow* window, double x, double y);
    static void ScrollCallback(GLFWwindow* window, double dx, double dy);

    static constexpr int kKeyCount = 512;
    static constexpr int kButtonCount = 8;

    std::array<bool, kKeyCount> keys{};
    std::array<bool, kKeyCount> keysPrev{};
    std::array<bool, kButtonCount> buttons{};
    std::array<bool, kButtonCount> buttonsPrev{};

    glm::vec2 mousePos{0.0f};
    glm::vec2 lastMousePos{0.0f};
    glm::vec2 mouseDelta{0.0f};
    glm::vec2 scrollDelta{0.0f};
    glm::vec2 scrollAccum{0.0f};
    bool firstMouse = true;
    bool guiWantsMouse = false;
    bool guiWantsKeyboard = false;
};

} // namespace webgl3d
