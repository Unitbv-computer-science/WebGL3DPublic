# Proiectele de semestru (proiecte/pNN_nume/{starter,solution}).
#
# Fata de un laborator, un proiect mai are:
#   - biblioteca comuna proiecte/common (webgl3d::proiect): scena luminata cu UBO, cer, teren,
#     camere, HUD, OBJ, spline; shaderele ei ajung in /common/shaders
#   - folderul proiecte/pNN_nume/assets (modele, texturi, relief), comun pentru starter si solution,
#     care ajunge in /proiect/assets
#   - rezolvarile se leaga si de proiecte/common/solution (webgl3d::proiect_extra): particule,
#     post-procesare, umbre, picking, apa; shaderele ei ajung in /extra/shaders
#
# Fisierele din <varianta>/shaders ajung, ca la laboratoare, in /lab/shaders. Daca printre ele sunt shadere
# WGSL (*.wgsl), proiectul se leaga si de webgl3d::webgpu (WebGPUApplication, ImGui desenat cu WebGPU): temele
# WebGPU (p21) si portarile pentru nota 10.

function(webgl_add_project target folder assets)
    cmake_parse_arguments(arg "EXTRA" "" "" ${ARGN})
    file(GLOB sources CONFIGURE_DEPENDS "${folder}/*.cpp" "${folder}/*.h")
    file(GLOB shaders CONFIGURE_DEPENDS "${folder}/shaders/*")
    add_executable(${target} ${sources} ${shaders})
    source_group("Shaders" FILES ${shaders})
    target_link_libraries(${target} PRIVATE webgl3d::proiect)
    file(GLOB wgsl_shaders CONFIGURE_DEPENDS "${folder}/shaders/*.wgsl")
    if(wgsl_shaders)
        target_link_libraries(${target} PRIVATE webgl3d::webgpu)
    endif()
    if(arg_EXTRA)
        target_link_libraries(${target} PRIVATE webgl3d::proiect_extra)
    endif()
    target_compile_definitions(${target} PRIVATE WEBGL3D_LAB_DIR="/lab")
    set_target_properties(${target} PROPERTIES FOLDER "Proiecte" SUFFIX ".html")

    set(preload "SHELL:--preload-file \"${WEBGL3D_PROJECT_COMMON_DIR}/shaders@/common/shaders\"")
    set(deps ${shaders})
    file(GLOB common_shaders CONFIGURE_DEPENDS "${WEBGL3D_PROJECT_COMMON_DIR}/shaders/*")
    list(APPEND deps ${common_shaders})
    if(arg_EXTRA)
        list(APPEND preload "SHELL:--preload-file \"${WEBGL3D_PROJECT_COMMON_DIR}/solution/shaders@/extra/shaders\"")
        file(GLOB extra_shaders CONFIGURE_DEPENDS "${WEBGL3D_PROJECT_COMMON_DIR}/solution/shaders/*")
        list(APPEND deps ${extra_shaders})
    endif()
    if(EXISTS "${folder}/shaders")
        list(APPEND preload "SHELL:--preload-file \"${folder}/shaders@/lab/shaders\"")
    endif()
    if(EXISTS "${assets}")
        list(APPEND preload "SHELL:--preload-file \"${assets}@/proiect/assets\"")
        file(GLOB_RECURSE asset_files CONFIGURE_DEPENDS "${assets}/*")
        list(APPEND deps ${asset_files})
    endif()
    target_link_options(${target} PRIVATE ${preload} "SHELL:--shell-file \"${WEBGL3D_SHELL_FILE}\"")
    set_property(TARGET ${target} APPEND PROPERTY LINK_DEPENDS ${deps} ${WEBGL3D_SHELL_FILE})
endfunction()

# webgl_add_project_pair(<pNN_nume>)
#
# Proiectele lipsa sunt ignorate: in repository-ul public sunt doar temele extrase in acel an.
function(webgl_add_project_pair name)
    set(base "${CMAKE_CURRENT_SOURCE_DIR}/${name}")
    if(EXISTS "${base}/starter/main.cpp")
        webgl_add_project(${name} "${base}/starter" "${base}/assets")
    endif()
    if(WEBGL3D_BUILD_SOLUTIONS AND EXISTS "${base}/solution/main.cpp")
        webgl_add_project(${name}_solution "${base}/solution" "${base}/assets" EXTRA)
    endif()
endfunction()
