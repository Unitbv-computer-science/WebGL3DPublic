# webgl_add_lab(<target> <folder>)
#
# Creeaza o pagina web (target.html + .js + .wasm + .data) pentru un laborator.
# Toate fisierele .cpp din <folder> sunt compilate. Shaderele din <folder>/shaders
# si folderul comun resources/ sunt impachetate in <target>.data si se citesc din
# sistemul de fisiere virtual: paths::Lab("shaders/x.vert"), paths::Resource("textures/x.png").
function(webgl_add_lab target folder)
    cmake_parse_arguments(arg "WEBGPU" "" "" ${ARGN})
    file(GLOB lab_sources CONFIGURE_DEPENDS "${folder}/*.cpp" "${folder}/*.h")
    file(GLOB lab_shaders CONFIGURE_DEPENDS "${folder}/shaders/*")
    add_executable(${target} ${lab_sources} ${lab_shaders})
    source_group("Shaders" FILES ${lab_shaders})
    if(arg_WEBGPU)
        target_link_libraries(${target} PRIVATE webgl3d::webgpu)
        set(shell "${WEBGL3D_WEBGPU_SHELL_FILE}")
    else()
        target_link_libraries(${target} PRIVATE webgl3d::engine)
        set(shell "${WEBGL3D_SHELL_FILE}")
    endif()
    target_compile_definitions(${target} PRIVATE WEBGL3D_LAB_DIR="/lab")
    set_target_properties(${target} PROPERTIES FOLDER "Labs" SUFFIX ".html")

    # "SHELL:" impiedica CMake sa elimine flag-urile --preload-file repetate.
    set(preload "")
    if(EXISTS "${folder}/shaders")
        list(APPEND preload "SHELL:--preload-file \"${folder}/shaders@/lab/shaders\"")
    endif()
    if(EXISTS "${folder}/assets")
        list(APPEND preload "SHELL:--preload-file \"${folder}/assets@/lab/assets\"")
    endif()
    list(APPEND preload "SHELL:--preload-file \"${WEBGL3D_RESOURCE_DIR}@/resources\"")
    target_link_options(${target} PRIVATE ${preload}
        "SHELL:--shell-file \"${shell}\"")

    # Daca se schimba un shader sau o resursa, pagina se reconstruieste (pachetul .data).
    file(GLOB_RECURSE resource_files CONFIGURE_DEPENDS "${WEBGL3D_RESOURCE_DIR}/*")
    set_property(TARGET ${target} APPEND PROPERTY LINK_DEPENDS
        ${lab_shaders} ${resource_files} ${shell})
endfunction()

# webgl_add_lab_pair(<numeLab>)
#
# Pentru labs/<numeLab>/starter si (daca exista si e activat) labs/<numeLab>/solution.
function(webgl_add_lab_pair name)
    set(base "${CMAKE_CURRENT_SOURCE_DIR}/${name}")
    if(EXISTS "${base}/starter")
        webgl_add_lab(${name} "${base}/starter")
    endif()
    if(WEBGL3D_BUILD_SOLUTIONS AND EXISTS "${base}/solution")
        webgl_add_lab(${name}_solution "${base}/solution")
    endif()
endfunction()

# webgl_add_webgpu_lab_pair(<numeLab>)
#
# La fel, pentru laboratoarele WebGPU (L13, L14): legate de webgl3d::webgpu, cu pagina web/shell_webgpu.html.
function(webgl_add_webgpu_lab_pair name)
    set(base "${CMAKE_CURRENT_SOURCE_DIR}/${name}")
    if(EXISTS "${base}/starter")
        webgl_add_lab(${name} "${base}/starter" WEBGPU)
    endif()
    if(WEBGL3D_BUILD_SOLUTIONS AND EXISTS "${base}/solution")
        webgl_add_lab(${name}_solution "${base}/solution" WEBGPU)
    endif()
endfunction()
