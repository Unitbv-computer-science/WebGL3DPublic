cmake_minimum_required(VERSION 3.24)

project(WebGL3D
    VERSION 0.1.0
    DESCRIPTION "Grafica 3D pentru Web cu WebGL2 si WebGPU (C++ -> WebAssembly) - engine si laboratoare"
    LANGUAGES C CXX)

if(NOT EMSCRIPTEN)
    message(FATAL_ERROR
        "Proiectul se compileaza doar cu Emscripten. Folositi preset-ul 'web' "
        "(cmake --preset web) sau 'emcmake cmake -B build/web'. Vezi README.md.")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Toate paginile ajung in build/<preset>/bin, ca sa fie usor de gasit si de servit.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

option(WEBGL3D_WITH_IMGUI "Panouri de parametri cu Dear ImGui" ON)
option(WEBGL3D_BUILD_LABS "Compileaza laboratoarele" ON)
option(WEBGL3D_BUILD_PROJECTS "Compileaza proiectele de semestru (proiecte/)" ON)
option(WEBGL3D_BUILD_SOLUTIONS "Compileaza si solutiile laboratoarelor (doar in repository-ul privat)" ON)

set(WEBGL3D_RESOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/resources" CACHE PATH "Folderul cu resurse comune")
set(WEBGL3D_SHELL_FILE "${CMAKE_CURRENT_SOURCE_DIR}/web/shell.html" CACHE FILEPATH "Pagina HTML a laboratoarelor")
set(WEBGL3D_WEBGPU_SHELL_FILE "${CMAKE_CURRENT_SOURCE_DIR}/web/shell_webgpu.html" CACHE FILEPATH "Pagina HTML a laboratoarelor WebGPU")

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
include(Dependencies)
include(WebGLLab)
include(WebGLProject)

add_subdirectory(engine)

if(WEBGL3D_BUILD_LABS)
    add_subdirectory(labs)
endif()

if(WEBGL3D_BUILD_PROJECTS AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/proiecte/CMakeLists.txt")
    add_subdirectory(proiecte)
endif()
