# Dependintele se descarca automat la prima configurare (FetchContent).
# GLFW nu se descarca aici: vine din portul Emscripten "contrib.glfw3"
# (implementarea GLFW 3.4 pentru browser, https://github.com/pongasoft/emscripten-glfw).

include(FetchContent)
set(FETCHCONTENT_QUIET OFF)

# --- GLM: matematica (vectori, matrice, quaternioane) -----------------------
set(GLM_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLM_BUILD_INSTALL OFF CACHE BOOL "" FORCE)
FetchContent_Declare(glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG 1.0.1
    GIT_SHALLOW TRUE)

# --- stb: incarcarea imaginilor (stb_image.h) -------------------------------
FetchContent_Declare(stb
    GIT_REPOSITORY https://github.com/nothings/stb.git
    GIT_TAG 6b5799bae8a1fe3792691ef4b72ae26434c3e799)

FetchContent_MakeAvailable(glm stb)

add_library(stb INTERFACE)
target_include_directories(stb SYSTEM INTERFACE ${stb_SOURCE_DIR})

# --- GLFW (port Emscripten) ---------------------------------------------------
add_library(glfw INTERFACE)
target_compile_options(glfw INTERFACE --use-port=contrib.glfw3)
target_link_options(glfw INTERFACE --use-port=contrib.glfw3)

# --- Dear ImGui: interfata pentru parametri ---------------------------------
if(WEBGL3D_WITH_IMGUI)
    FetchContent_Declare(imgui
        GIT_REPOSITORY https://github.com/ocornut/imgui.git
        GIT_TAG v1.91.5
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(imgui)

    add_library(imgui STATIC
        ${imgui_SOURCE_DIR}/imgui.cpp
        ${imgui_SOURCE_DIR}/imgui_draw.cpp
        ${imgui_SOURCE_DIR}/imgui_tables.cpp
        ${imgui_SOURCE_DIR}/imgui_widgets.cpp
        ${imgui_SOURCE_DIR}/imgui_demo.cpp
        ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
        ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp)
    target_include_directories(imgui PUBLIC ${imgui_SOURCE_DIR} ${imgui_SOURCE_DIR}/backends)
    target_link_libraries(imgui PUBLIC glfw)
endif()
