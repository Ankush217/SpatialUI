include_guard(GLOBAL)

# The high-level SDK needs the same precompiled shaders and fonts as Tensor.
function(spatialui_add_app target)
    add_executable(${target} ${ARGN})
    target_link_libraries(${target} PRIVATE SpatialUI::SDK)
    if(TARGET SpatialUIGlassShaders_tensor)
        spatialui_use_glass(${target} tensor)
    else()
        get_target_property(assets SpatialUI::SDK SPATIALUI_ASSETS_DIR)
        add_custom_target(${target}_spatialui_assets
            COMMAND "${CMAKE_COMMAND}" "-Dsource=${assets}" "-Ddestination=$<TARGET_FILE_DIR:${target}>"
                -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/SpatialUIStage.cmake"
            VERBATIM)
        add_dependencies(${target} ${target}_spatialui_assets)
    endif()
endfunction()

# Stage an installed-SDK consumer as a folder; running the build never
# installs to the system. Windows drivers and their Vulkan loader stay on
# the host. Native Windows/UCRT64 is the supported DLL packaging route.
function(spatialui_install_app target)
    get_target_property(assets SpatialUI::SDK SPATIALUI_ASSETS_DIR)
    if(NOT assets)
        message(FATAL_ERROR "Use spatialui_install_app after find_package(SpatialUI).")
    endif()
    if(WIN32 AND NOT CMAKE_CROSSCOMPILING)
        get_filename_component(runtime_dir "${CMAKE_CXX_COMPILER}" DIRECTORY)
        install(TARGETS ${target} RUNTIME_DEPENDENCY_SET "${target}_runtime" RUNTIME DESTINATION ".")
        install(RUNTIME_DEPENDENCY_SET "${target}_runtime"
            DIRECTORIES "${runtime_dir}"
            PRE_EXCLUDE_REGEXES "^[Aa][Pp][Ii]-[Mm][Ss]-" "^[Ee][Xx][Tt]-[Mm][Ss]-" "^[Vv][Uu][Ll][Kk][Aa][Nn]-1\\.dll$"
            POST_EXCLUDE_REGEXES "[/\\\\]([Ss][Yy][Ss][Tt][Ee][Mm]32|[Ss][Yy][Ss][Ww][Oo][Ww]64)[/\\\\]"
            RUNTIME DESTINATION ".")
    else()
        install(TARGETS ${target} RUNTIME DESTINATION ".")
    endif()
    install(DIRECTORY "${assets}/" DESTINATION ".")
endfunction()
