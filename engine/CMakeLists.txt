file(GLOB_RECURSE engine_sources CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")
file(GLOB_RECURSE engine_headers CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/include/*.h")

add_library(webgl3d_engine STATIC ${engine_sources} ${engine_headers})
add_library(webgl3d::engine ALIAS webgl3d_engine)
set_target_properties(webgl3d_engine PROPERTIES FOLDER "Engine")

target_include_directories(webgl3d_engine PUBLIC include)
target_link_libraries(webgl3d_engine PUBLIC glfw glm::glm PRIVATE stb)
target_compile_definitions(webgl3d_engine PUBLIC
    WEBGL3D_RESOURCE_DIR="/resources"
    GLM_ENABLE_EXPERIMENTAL
    GLFW_INCLUDE_NONE)

# WebGL2 (OpenGL ES 3.0). -sALLOW_MEMORY_GROWTH: texturile si modelele mari nu mai dau "out of memory".
target_link_options(webgl3d_engine PUBLIC
    -sMIN_WEBGL_VERSION=2
    -sMAX_WEBGL_VERSION=2
    -sALLOW_MEMORY_GROWTH=1
    -sEXIT_RUNTIME=0
    "$<$<CONFIG:Debug>:-sASSERTIONS=2>"
    "$<$<CONFIG:Debug>:-gsource-map>")

if(WEBGL3D_WITH_IMGUI)
    target_link_libraries(webgl3d_engine PUBLIC imgui)
    target_compile_definitions(webgl3d_engine PUBLIC WEBGL3D_WITH_IMGUI=1)
endif()

target_compile_options(webgl3d_engine PRIVATE -Wall -Wextra -Wpedantic)

# Partea WebGPU (L13, L14) este o biblioteca separata.
add_subdirectory(webgpu)
