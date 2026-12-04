# Biblioteca pentru laboratoarele WebGPU (L13, L14): WebGPUApplication + utilitare.
# Foloseste din engine doar partile care nu depind de WebGL (Input, Log, Paths, Camera,
# GeometryGenerator, ReadImage). webgpu.h / webgpu_cpp.h vin din portul Emscripten "emdawnwebgpu"
# (implementarea Dawn pentru browser), descarcat automat la prima compilare.
file(GLOB_RECURSE webgpu_sources CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")
file(GLOB_RECURSE webgpu_headers CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/include/*.h")

add_library(webgl3d_webgpu STATIC ${webgpu_sources} ${webgpu_headers})
add_library(webgl3d::webgpu ALIAS webgl3d_webgpu)
set_target_properties(webgl3d_webgpu PROPERTIES FOLDER "Engine")

target_include_directories(webgl3d_webgpu PUBLIC include)
target_link_libraries(webgl3d_webgpu PUBLIC webgl3d::engine)
target_compile_options(webgl3d_webgpu PUBLIC --use-port=emdawnwebgpu)
target_link_options(webgl3d_webgpu PUBLIC --use-port=emdawnwebgpu)
target_compile_options(webgl3d_webgpu PRIVATE -Wall -Wextra -Wpedantic)
