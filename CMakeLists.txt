cmake_minimum_required(VERSION 3.24)

project(SpatialUI VERSION 0.9.2 LANGUAGES CXX)

include(GNUInstallDirs)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(SPATIALUI_BUILD_ENGINE "Build the original renderer and demo targets" ON)
option(SPATIALUI_BUILD_GLASS "Build the reusable Vulkan Glass toolkit" ON)
option(SPATIALUI_BUILD_CALCULATOR "Build the native GPU calculator" ON)
option(SPATIALUI_BUILD_GLASS_EXAMPLES "Build the Glass timer example" ON)
option(SPATIALUI_BUILD_TENSOR "Build the tensor-native scene and demo" ON)
option(SPATIALUI_REGISTER_GPU_TESTS "Register windowed Vulkan tests with CTest" OFF)

option(SPATIALUI_BUILD_ILLUSTRATED_FILM "Build the optional SVG illustration and film layer" OFF)

find_package(Vulkan 1.3 REQUIRED)
find_package(glfw3 3.4 CONFIG REQUIRED)
find_package(Freetype REQUIRED)
find_program(GLSLC glslc HINTS "$ENV{VULKAN_SDK}/Bin" "$ENV{VULKAN_SDK}/bin" REQUIRED)

if(SPATIALUI_REGISTER_GPU_TESTS)
    enable_testing()
endif()

if(SPATIALUI_BUILD_ILLUSTRATED_FILM)
    find_package(PkgConfig REQUIRED)
    find_package(OpenGL REQUIRED)
    pkg_check_modules(SPATIAL_ILLUSTRATION REQUIRED IMPORTED_TARGET librsvg-2.0>=2.46 cairo)
    add_library(SpatialUIIllustration STATIC src/Animation/IllustratedFilm.cpp)
    add_library(SpatialUI::Illustration ALIAS SpatialUIIllustration)
    target_include_directories(SpatialUIIllustration PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
    target_link_libraries(SpatialUIIllustration PRIVATE glfw OpenGL::GL PkgConfig::SPATIAL_ILLUSTRATION)
    add_executable(SpatialPondFilm examples/pond_film.cpp)
    target_link_libraries(SpatialPondFilm PRIVATE SpatialUI::Illustration)
    set_target_properties(SpatialPondFilm PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/illustration")
    add_custom_target(SpatialPondFilm_art
        COMMAND "${CMAKE_COMMAND}" -E make_directory "$<TARGET_FILE_DIR:SpatialPondFilm>"
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${CMAKE_CURRENT_SOURCE_DIR}/examples/assets/pond-art.svg" "$<TARGET_FILE_DIR:SpatialPondFilm>/pond-art.svg" VERBATIM)
    add_dependencies(SpatialPondFilm SpatialPondFilm_art)
    enable_testing()
    add_test(NAME illustrated_film COMMAND SpatialPondFilm --verify)
    add_test(NAME illustrated_film_budget COMMAND ${CMAKE_COMMAND} "-DROOT=${CMAKE_CURRENT_SOURCE_DIR}" -P "${CMAKE_CURRENT_SOURCE_DIR}/test/IllustratedFilmBudget.cmake")
endif()

if(SPATIALUI_BUILD_GLASS)
    add_library(SpatialUIGlass STATIC src/Glass/Runtime.cpp src/Glass/Scene.cpp)
    add_library(SpatialUI::Glass ALIAS SpatialUIGlass)
    target_include_directories(SpatialUIGlass PUBLIC
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
        "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>")
    set_target_properties(SpatialUIGlass PROPERTIES EXPORT_NAME Glass)
    target_compile_features(SpatialUIGlass PUBLIC cxx_std_20)
    target_link_libraries(SpatialUIGlass PRIVATE Vulkan::Vulkan glfw Freetype::Freetype)
    if(NOT MSVC)
        target_compile_options(SpatialUIGlass PRIVATE -Wall -Wextra -Wpedantic -Wno-missing-field-initializers)
    endif()

    set(store "${CMAKE_CURRENT_BINARY_DIR}/glass-assets")
    set_property(TARGET SpatialUIGlass PROPERTY SPATIALUI_GLASS_STORE "${store}")
    set_property(TARGET SpatialUIGlass PROPERTY SPATIALUI_GLASS_FONT "${CMAKE_CURRENT_SOURCE_DIR}/Inter.ttf")
    set(shader "${CMAKE_CURRENT_SOURCE_DIR}/shaders")
    file(GLOB includes CONFIGURE_DEPENDS "${shader}/glass/*.glsl" "${shader}/calculator/*.glsl" "${shader}/tensor/*.glsl")
    set(shader_sets scene)
    if(SPATIALUI_BUILD_TENSOR)
        list(APPEND shader_sets tensor)
    endif()
    if(SPATIALUI_BUILD_CALCULATOR)
        list(APPEND shader_sets calculator)
    endif()
    foreach(program IN LISTS shader_sets)
        set(outputs)
        foreach(ext vert frag comp)
            if(ext STREQUAL "vert")
                set(input "${shader}/glass/fullscreen.vert")
            elseif(program STREQUAL "calculator")
                set(input "${shader}/calculator/calc.${ext}")
            elseif(program STREQUAL "tensor")
                set(input "${shader}/tensor/ui.${ext}")
            else()
                set(input "${shader}/glass/scene.${ext}")
            endif()
            set(output "${store}/${program}/ui.${ext}.spv")
            add_custom_command(OUTPUT "${output}"
                COMMAND "${CMAKE_COMMAND}" -E make_directory "${store}/${program}"
                COMMAND "${GLSLC}" "${input}" -o "${output}" --target-env=vulkan1.1
                DEPENDS "${input}" ${includes} VERBATIM)
            list(APPEND outputs "${output}")
        endforeach()
        if(program STREQUAL "tensor")
            set(input "${shader}/tensor/ui.frag")
            set(output "${store}/tensor/ui-rt.frag.spv")
            add_custom_command(OUTPUT "${output}"
                COMMAND "${CMAKE_COMMAND}" -E make_directory "${store}/tensor"
                COMMAND "${GLSLC}" "${input}" -DSPATIALUI_UI_RT=1 -o "${output}" --target-env=vulkan1.2
                DEPENDS "${input}" ${includes} VERBATIM)
            list(APPEND outputs "${output}")
            foreach(liquid_pass IN ITEMS ui-liquid ui-liquid-rt)
                set(liquid_flags -DSPATIALUI_LIQUID_GLASS=1)
                set(liquid_vk vulkan1.1)
                if(liquid_pass STREQUAL "ui-liquid-rt")
                    list(APPEND liquid_flags -DSPATIALUI_UI_RT=1)
                    set(liquid_vk vulkan1.2)
                endif()
                set(output "${store}/tensor/${liquid_pass}.frag.spv")
                add_custom_command(OUTPUT "${output}"
                    COMMAND "${CMAKE_COMMAND}" -E make_directory "${store}/tensor"
                    COMMAND "${GLSLC}" "${input}" ${liquid_flags} -o "${output}" --target-env=${liquid_vk}
                    DEPENDS "${input}" ${includes} VERBATIM)
                list(APPEND outputs "${output}")
            endforeach()
            set(input "${shader}/tensor/viewport.comp")
            set(output "${store}/tensor/viewport.comp.spv")
            add_custom_command(OUTPUT "${output}"
                COMMAND "${CMAKE_COMMAND}" -E make_directory "${store}/tensor"
                COMMAND "${GLSLC}" "${input}" -o "${output}" --target-env=vulkan1.1
                DEPENDS "${input}" ${includes} VERBATIM)
            list(APPEND outputs "${output}")
            set(output "${store}/tensor/viewport-rt.comp.spv")
            add_custom_command(OUTPUT "${output}"
                COMMAND "${CMAKE_COMMAND}" -E make_directory "${store}/tensor"
                COMMAND "${GLSLC}" "${input}" -DSPATIALUI_VIEWPORT_RT=1 -o "${output}" --target-env=vulkan1.2
                DEPENDS "${input}" ${includes} VERBATIM)
            list(APPEND outputs "${output}")
        endif()
        add_custom_target(SpatialUIGlassShaders_${program} DEPENDS ${outputs})
    endforeach()
    # Wire one app to the toolkit and copy the standard shaders and font.
    # EXTERNAL CODE: add_executable(my_app main.cpp); spatialui_use_glass(my_app)
    function(spatialui_use_glass target)
        set(program scene)
        if(ARGC GREATER 1)
            set(program "${ARGV1}")
        endif()
        if(NOT TARGET SpatialUIGlassShaders_${program})
            message(FATAL_ERROR "Unknown SpatialUI Glass program: ${program}")
        endif()
        get_property(root TARGET SpatialUIGlass PROPERTY SPATIALUI_GLASS_STORE)
        get_property(font TARGET SpatialUIGlass PROPERTY SPATIALUI_GLASS_FONT)
        get_filename_component(font_folder "${font}" DIRECTORY)
        target_link_libraries(${target} PRIVATE SpatialUI::Glass)
        add_custom_target(${target}_glass_assets
            COMMAND "${CMAKE_COMMAND}" -E make_directory "$<TARGET_FILE_DIR:${target}>/spatialui-shaders/${program}"
            COMMAND "${CMAKE_COMMAND}" -E copy_directory "${root}/${program}" "$<TARGET_FILE_DIR:${target}>/spatialui-shaders/${program}"
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${font}" "$<TARGET_FILE_DIR:${target}>/Inter.ttf"
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${font_folder}/Inter-LICENSE.txt" "$<TARGET_FILE_DIR:${target}>/Inter-LICENSE.txt"
            COMMAND "${CMAKE_COMMAND}" -E copy_directory "${font_folder}/fonts" "$<TARGET_FILE_DIR:${target}>/fonts"
            VERBATIM)
        add_dependencies(${target}_glass_assets SpatialUIGlassShaders_${program})
        add_dependencies(${target} ${target}_glass_assets)
    endfunction()
    # Call after enable_testing() in a downstream project.
    function(spatialui_add_glass_test target source)
        add_executable(${target} "${source}")
        set_target_properties(${target} PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/bin/${target}")
        spatialui_use_glass(${target})
        add_test(NAME ${target} COMMAND ${target} ${ARGN})
        set_tests_properties(${target} PROPERTIES TIMEOUT 240)
    endfunction()
    if(SPATIALUI_BUILD_TENSOR)
        find_package(PkgConfig REQUIRED)
        pkg_check_modules(SPATIAL_TEXT REQUIRED IMPORTED_TARGET pangoft2 fontconfig glib-2.0)
        if(WIN32)
            set(spatial_ime src/Tensor/ImeFallback.cpp)
        elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
            pkg_check_modules(SPATIAL_DESKTOP REQUIRED IMPORTED_TARGET gio-2.0 atspi-2 gtk+-3.0)
            set(spatial_ime src/Tensor/Ime.cpp)
        else()
            set(spatial_ime src/Tensor/ImeFallback.cpp)
        endif()
        pkg_check_modules(SPATIAL_ASSET REQUIRED IMPORTED_TARGET gdk-pixbuf-2.0)
        enable_language(C)
        find_package(glm CONFIG REQUIRED)
        add_library(SpatialUITensor STATIC src/Tensor/Scene.cpp src/Tensor/TextEngine.cpp src/Tensor/Replay.cpp src/Tensor/Accessibility.cpp ${spatial_ime} src/Tensor/Document.cpp src/Tensor/Film.cpp src/Tensor/Viewport3D.cpp src/Tensor/Wood.cpp src/Tensor/Asset.cpp src/Tensor/Image.cpp third_party/ufbx/ufbx.c)
        target_include_directories(SpatialUITensor PRIVATE third_party/cgltf third_party/ufbx)
        target_link_libraries(SpatialUITensor PRIVATE PkgConfig::SPATIAL_TEXT PkgConfig::SPATIAL_ASSET Freetype::Freetype glm::glm)
        if(TARGET PkgConfig::SPATIAL_DESKTOP)
            target_link_libraries(SpatialUITensor PRIVATE PkgConfig::SPATIAL_DESKTOP)
            target_compile_definitions(SpatialUITensor PRIVATE SPATIALUI_ATSPI=1)
        endif()
        add_library(SpatialUI::Tensor ALIAS SpatialUITensor)
        target_link_libraries(SpatialUITensor PUBLIC SpatialUI::Glass PRIVATE glfw)
        function(spatialui_use_tensor target)
            spatialui_use_glass(${target} tensor)
            target_link_libraries(${target} PRIVATE SpatialUI::Tensor)
        endfunction()
        set_target_properties(SpatialUITensor PROPERTIES EXPORT_NAME Tensor)
        add_library(SpatialUISDK STATIC src/Tensor/App.cpp)
        add_library(SpatialUI::SDK ALIAS SpatialUISDK)
        target_link_libraries(SpatialUISDK PUBLIC SpatialUI::Tensor)
        set_target_properties(SpatialUISDK PROPERTIES EXPORT_NAME SDK)
        add_dependencies(SpatialUISDK SpatialUIGlassShaders_tensor)

        include(cmake/SpatialUIApps.cmake)
        spatialui_add_app(SpatialStarter starter/main.cpp)
        set_target_properties(SpatialStarter PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/starter")

        # An installed developer SDK is prefix-relative and does not need the
        # engine source or glslc to build a new application.
        include(CMakePackageConfigHelpers)
        set(SPATIALUI_INSTALL_ASSETS "${CMAKE_INSTALL_DATADIR}/SpatialUI")
        set(spatial_package_dir "${CMAKE_INSTALL_LIBDIR}/cmake/SpatialUI")
        configure_package_config_file(cmake/SpatialUIConfig.cmake.in
            "${CMAKE_CURRENT_BINARY_DIR}/SpatialUIConfig.cmake"
            INSTALL_DESTINATION "${spatial_package_dir}"
            PATH_VARS SPATIALUI_INSTALL_ASSETS)
        write_basic_package_version_file("${CMAKE_CURRENT_BINARY_DIR}/SpatialUIConfigVersion.cmake"
            VERSION "${PROJECT_VERSION}" COMPATIBILITY SameMinorVersion)
        install(TARGETS SpatialUISDK SpatialUITensor SpatialUIGlass EXPORT SpatialUITargets
            ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}" COMPONENT SDK)
        install(EXPORT SpatialUITargets NAMESPACE SpatialUI:: DESTINATION "${spatial_package_dir}" COMPONENT SDK)
        install(FILES "${CMAKE_CURRENT_BINARY_DIR}/SpatialUIConfig.cmake"
            "${CMAKE_CURRENT_BINARY_DIR}/SpatialUIConfigVersion.cmake" cmake/SpatialUIApps.cmake cmake/SpatialUIStage.cmake
            DESTINATION "${spatial_package_dir}" COMPONENT SDK)
        install(DIRECTORY include/SpatialUI/Tensor include/SpatialUI/Glass include/SpatialUI/Core
            DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/SpatialUI" COMPONENT SDK)
        install(FILES include/SpatialUI/App.hpp
            DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/SpatialUI" COMPONENT SDK)
        install(FILES Inter.ttf Inter-LICENSE.txt LICENSE THIRD-PARTY-NOTICES.md
            DESTINATION "${SPATIALUI_INSTALL_ASSETS}" COMPONENT SDK)
        install(DIRECTORY fonts DESTINATION "${SPATIALUI_INSTALL_ASSETS}" COMPONENT SDK)
        install(DIRECTORY "${store}/tensor" DESTINATION "${SPATIALUI_INSTALL_ASSETS}/spatialui-shaders"
            COMPONENT SDK FILES_MATCHING PATTERN "*.spv")
        install(FILES RoadBook.md docs.md DESTINATION "." COMPONENT SDK)
        install(DIRECTORY docs/ DESTINATION docs COMPONENT SDK FILES_MATCHING PATTERN "*.md")
        install(DIRECTORY starter/ DESTINATION "${CMAKE_INSTALL_DATADIR}/SpatialUI-Starter" COMPONENT SDK)

        add_executable(SpatialTensorLab examples/tensor_lab.cpp)
        set_target_properties(SpatialTensorLab PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/tensor")
        spatialui_use_tensor(SpatialTensorLab)
        add_executable(SpatialSidebar examples/sidebar.cpp)
        set_target_properties(SpatialSidebar PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/sidebar")
        spatialui_use_tensor(SpatialSidebar)
        add_executable(SpatialTimeline examples/timeline.cpp)
        set_target_properties(SpatialTimeline PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/timeline")
        spatialui_use_tensor(SpatialTimeline)
        add_executable(SpatialWorkbench examples/workbench.cpp)
        set_target_properties(SpatialWorkbench PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/workbench")
        spatialui_use_tensor(SpatialWorkbench)
        add_executable(SpatialStudio examples/studio.cpp)
        set_target_properties(SpatialStudio PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/studio")
        spatialui_use_tensor(SpatialStudio)
        add_executable(SpatialLightingLab examples/lighting_lab.cpp)
        set_target_properties(SpatialLightingLab PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/lighting")
        spatialui_use_tensor(SpatialLightingLab)
        add_executable(SpatialLiquidGlassLab examples/liquid_glass_lab.cpp)
        set_target_properties(SpatialLiquidGlassLab PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/liquid-glass")
        spatialui_use_tensor(SpatialLiquidGlassLab)
        foreach(entry IN ITEMS "SpatialScrollLab;scroll_lab;scroll" "SpatialPaletteLab;palette_lab;palette" "SpatialShelfLab;shelf_lab;shelf" "SpatialDataLab;data_lab;data" "SpatialDocument;document;document")
            list(GET entry 0 lab_target)
            list(GET entry 1 lab_source)
            list(GET entry 2 lab_folder)
            add_executable(${lab_target} examples/${lab_source}.cpp)
            set_target_properties(${lab_target} PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/${lab_folder}")
            spatialui_use_tensor(${lab_target})
        endforeach()
        add_executable(SpatialClearGlass examples/clear_glass.cpp)
        set_target_properties(SpatialClearGlass PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/clear-glass")
        spatialui_use_tensor(SpatialClearGlass)
        add_executable(SpatialMaterialLab examples/material_lab.cpp)
        set_target_properties(SpatialMaterialLab PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/materials")
        spatialui_use_tensor(SpatialMaterialLab)
        add_executable(SpatialWoodButton examples/wood_button.cpp)
        set_target_properties(SpatialWoodButton PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/materials")
        spatialui_use_tensor(SpatialWoodButton)
        add_executable(SpatialMotionLab examples/motion_lab.cpp)
        set_target_properties(SpatialMotionLab PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/motion")
        spatialui_use_tensor(SpatialMotionLab)
        add_executable(SpatialPrism examples/prism.cpp)
        set_target_properties(SpatialPrism PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/prism")
        spatialui_use_tensor(SpatialPrism)
        add_executable(SpatialVectorFilm examples/vector_film.cpp)
        set_target_properties(SpatialVectorFilm PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/film")
        spatialui_use_tensor(SpatialVectorFilm)
        add_executable(SpatialViewport3D examples/viewport3d.cpp)
        set_target_properties(SpatialViewport3D PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/viewport")
        spatialui_use_tensor(SpatialViewport3D)
        add_custom_target(SpatialViewport3D_models
            COMMAND "${CMAKE_COMMAND}" -E make_directory "$<TARGET_FILE_DIR:SpatialViewport3D>"
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/examples/assets/orbit-rover.glb" "$<TARGET_FILE_DIR:SpatialViewport3D>/orbit-rover.glb"
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/examples/assets/rig-prism.glb" "$<TARGET_FILE_DIR:SpatialViewport3D>/rig-prism.glb" VERBATIM)
        add_dependencies(SpatialViewport3D SpatialViewport3D_models)
        if(SPATIALUI_REGISTER_GPU_TESTS)
            spatialui_add_app(SpatialSDKTest starter/smoke.cpp)
            set_target_properties(SpatialSDKTest PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/sdk-test")
            add_executable(SpatialImageTest test/ImageTest.cpp)
            set_target_properties(SpatialImageTest PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/SpatialImageTest")
            spatialui_use_tensor(SpatialImageTest)
            spatialui_add_app(SpatialLiveTensorTest test/LiveTensorTest.cpp)
            set_target_properties(SpatialLiveTensorTest PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/SpatialLiveTensorTest")
            add_test(NAME tensor_live_gpu COMMAND SpatialLiveTensorTest)
            set_tests_properties(tensor_live_gpu PROPERTIES TIMEOUT 240)
            add_test(NAME tensor_image_gpu COMMAND SpatialImageTest)
            add_test(NAME tensor_sidebar_gpu COMMAND SpatialSidebar --self-test)
            set_tests_properties(tensor_image_gpu tensor_sidebar_gpu PROPERTIES TIMEOUT 240)
            add_test(NAME spatial_sdk_package COMMAND SpatialSDKTest --check-package)
            set_tests_properties(spatial_sdk_package PROPERTIES LABELS portable)
            add_test(NAME spatial_sdk_gpu COMMAND SpatialSDKTest)
            set_tests_properties(spatial_sdk_gpu PROPERTIES TIMEOUT 240)
            add_test(NAME tensor_timeline_workflow_gpu COMMAND SpatialTimeline --self-test)
            add_test(NAME tensor_lighting_gpu COMMAND SpatialLightingLab --self-test)
            add_test(NAME tensor_liquid_glass_gpu COMMAND SpatialLiquidGlassLab --self-test)
            set_tests_properties(tensor_liquid_glass_gpu PROPERTIES TIMEOUT 240)
            add_test(NAME tensor_lighting_optional_rt_gpu COMMAND SpatialLightingLab --self-test --hardware-rt --offscreen)
            set_tests_properties(tensor_lighting_gpu tensor_lighting_optional_rt_gpu PROPERTIES TIMEOUT 240)
            set_tests_properties(tensor_timeline_workflow_gpu PROPERTIES TIMEOUT 240)
            add_test(NAME tensor_viewport3d_textured_import COMMAND SpatialViewport3D --info)
            set_tests_properties(tensor_viewport3d_textured_import PROPERTIES LABELS portable
                PASS_REGULAR_EXPRESSION "1 textures" TIMEOUT 30)
            add_test(NAME tensor_viewport3d_rig_import COMMAND SpatialViewport3D --info --model "$<TARGET_FILE_DIR:SpatialViewport3D>/rig-prism.glb")
            set_tests_properties(tensor_viewport3d_rig_import PROPERTIES LABELS portable
                PASS_REGULAR_EXPRESSION "Clip 0:" TIMEOUT 30)
            add_test(NAME tensor_viewport3d_gpu COMMAND SpatialViewport3D --self-test)
            add_test(NAME tensor_viewport3d_rig_gpu COMMAND SpatialViewport3D --asset-self-test)
            set_tests_properties(tensor_viewport3d_gpu tensor_viewport3d_rig_gpu PROPERTIES TIMEOUT 240)
            add_test(NAME tensor_film_gpu COMMAND SpatialVectorFilm --verify)
            set_tests_properties(tensor_film_gpu PROPERTIES TIMEOUT 240)
            add_test(NAME tensor_prism_gpu COMMAND SpatialPrism --self-test)
            set_tests_properties(tensor_prism_gpu PROPERTIES TIMEOUT 240)
            add_test(NAME tensor_motion_gpu COMMAND SpatialMotionLab --self-test)
            set_tests_properties(tensor_motion_gpu PROPERTIES TIMEOUT 240)
            add_test(NAME tensor_materials_gpu COMMAND SpatialMaterialLab --self-test)
            add_test(NAME tensor_wood_gpu COMMAND SpatialMaterialLab --wood --self-test)
            add_test(NAME tensor_wood_button_gpu COMMAND SpatialWoodButton --self-test)
            set_tests_properties(tensor_wood_gpu tensor_wood_button_gpu PROPERTIES TIMEOUT 240)
            set_tests_properties(tensor_materials_gpu PROPERTIES TIMEOUT 240)
            add_test(NAME tensor_clear_glass_gpu COMMAND SpatialClearGlass --self-test)
            set_tests_properties(tensor_clear_glass_gpu PROPERTIES TIMEOUT 240)
            foreach(entry IN ITEMS "SpatialScrollTest;ScrollTest;scroll" "SpatialPaletteTest;PaletteTest;palette" "SpatialBackShelfTest;BackShelfTest;back_shelf" "SpatialDataViewTest;DataViewTest;data_views" "SpatialDocumentTest;DocumentTest;document")
                list(GET entry 0 test_target)
                list(GET entry 1 test_source)
                list(GET entry 2 test_name)
                add_executable(${test_target} test/${test_source}.cpp)
                set_target_properties(${test_target} PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/${test_target}")
                spatialui_use_tensor(${test_target})
                add_test(NAME tensor_${test_name}_gpu COMMAND ${test_target})
                set_tests_properties(tensor_${test_name}_gpu PROPERTIES TIMEOUT 240)
            endforeach()
            add_executable(SpatialTensorTest test/TensorTest.cpp)
            set_target_properties(SpatialTensorTest PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/SpatialTensorTest")
            spatialui_use_tensor(SpatialTensorTest)
            add_test(NAME tensor_scene_gpu COMMAND SpatialTensorTest)
            set_tests_properties(tensor_scene_gpu PROPERTIES TIMEOUT 240)
            add_executable(SpatialWorkflowTest test/WorkflowTest.cpp)
            set_target_properties(SpatialWorkflowTest PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/SpatialWorkflowTest")
            spatialui_use_tensor(SpatialWorkflowTest)
            add_test(NAME tensor_workflow_gpu COMMAND SpatialWorkflowTest)
            set_tests_properties(tensor_workflow_gpu PROPERTIES TIMEOUT 240)
            add_executable(SpatialViewsTest test/ViewsTest.cpp)
            set_target_properties(SpatialViewsTest PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/SpatialViewsTest")
            spatialui_use_tensor(SpatialViewsTest)
            add_test(NAME tensor_views_gpu COMMAND SpatialViewsTest)
            set_tests_properties(tensor_views_gpu PROPERTIES TIMEOUT 240)
            add_executable(SpatialStudioTest test/StudioTest.cpp)
            set_target_properties(SpatialStudioTest PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/SpatialStudioTest")
            spatialui_use_tensor(SpatialStudioTest)
            add_test(NAME tensor_studio_gpu COMMAND SpatialStudioTest)
            set_tests_properties(tensor_studio_gpu PROPERTIES TIMEOUT 240)
        endif()
    endif()
    if(SPATIALUI_BUILD_CALCULATOR)
        add_executable(SpatialCalculator src/Calculator/main.cpp)
        # The calculator uses a custom keyboard mapping, so it includes GLFW's key constants.
        target_link_libraries(SpatialCalculator PRIVATE glfw)
        set_target_properties(SpatialCalculator PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/calculator")
        spatialui_use_glass(SpatialCalculator calculator)
        if(SPATIALUI_REGISTER_GPU_TESTS)
            add_test(NAME calculator_gpu COMMAND SpatialCalculator --self-test)
            set_tests_properties(calculator_gpu PROPERTIES TIMEOUT 240)
        endif()
    endif()
    if(SPATIALUI_BUILD_GLASS_EXAMPLES)
        add_executable(SpatialFocus examples/focus.cpp)
        set_target_properties(SpatialFocus PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/focus")
        spatialui_use_glass(SpatialFocus)
        if(SPATIALUI_REGISTER_GPU_TESTS)
            add_test(NAME focus_timer_gpu COMMAND SpatialFocus --self-test)
            set_tests_properties(focus_timer_gpu PROPERTIES TIMEOUT 240)
        endif()
    endif()
    if(SPATIALUI_REGISTER_GPU_TESTS)
        spatialui_add_glass_test(SpatialGlassTest test/GlassTest.cpp)
    endif()
elseif(SPATIALUI_BUILD_CALCULATOR OR SPATIALUI_BUILD_GLASS_EXAMPLES OR SPATIALUI_BUILD_TENSOR)
    message(FATAL_ERROR "Set SPATIALUI_BUILD_GLASS=ON or disable the Glass apps")
endif()

if(SPATIALUI_BUILD_ENGINE)
find_package(glm CONFIG REQUIRED)
find_package(VulkanMemoryAllocator CONFIG QUIET)
if(NOT TARGET GPUOpen::VulkanMemoryAllocator)
    find_path(SPATIALUI_VMA_INCLUDE vk_mem_alloc.h PATH_SUFFIXES vma REQUIRED)
    add_library(SpatialUIVmaHeaders INTERFACE)
    add_library(GPUOpen::VulkanMemoryAllocator ALIAS SpatialUIVmaHeaders)
    target_include_directories(SpatialUIVmaHeaders SYSTEM INTERFACE "${SPATIALUI_VMA_INCLUDE}")
endif()
find_package(harfbuzz CONFIG REQUIRED)

set(SPATIALUI_SOURCES
    src/Application/Application.cpp
    src/Application/Engine.cpp
    src/Application/Window.cpp
    src/Core/FrameTimer.cpp
    src/Input/InputState.cpp
    src/Materials/Material.cpp
    src/Renderer/Camera.cpp
    src/Renderer/OrbitController.cpp
    src/Renderer/Renderer.cpp
    src/Renderer/TextOverlayRenderer.cpp
    src/Scene/MeshFactory.cpp
    src/Scene/Scene.cpp
    src/Text/Font/FreeTypeLoader.cpp
    src/Text/Font/FontMetrics.cpp
    src/Text/Font/GlyphMetrics.cpp
    src/Text/Font/GlyphOutline.cpp
    src/Text/Font/Kerning.cpp
    src/Text/Font/CharacterMap.cpp
    src/Text/Shaping/HarfBuzzShaper.cpp
    src/Text/Shaping/BidiAlgorithm.cpp
    src/Text/Shaping/LigatureHandler.cpp
    src/Text/Shaping/ScriptDetector.cpp
    src/Text/Shaping/TextBuffer.cpp
    src/Text/Shaping/ShapingResult.cpp
    src/Text/MSDF/SignedDistance.cpp
    src/Text/MSDF/MultiChannelSDF.cpp
    src/Text/MSDF/EdgeColoring.cpp
    src/Text/MSDF/MSDFGenerator.cpp
    src/Text/MSDF/AtlasPacker.cpp
    src/Text/MSDF/AtlasPage.cpp
    src/Text/Render/TextPipeline.cpp
    src/Text/Render/TextVertexBuffer.cpp
    src/Text/Render/TextBatcher.cpp
    src/Text/Render/TextDrawPass.cpp
    src/Text/Render/TextRenderer.cpp
    src/Text/Atlas/FontAtlas.cpp
    src/Text/Atlas/AtlasTexture.cpp
    src/Text/FontManager.cpp
    src/Text/FontDescriptor.cpp
    src/Text/GlyphCache.cpp
    src/Text/InterFont.cpp
    src/Text/Layout/TextLayout.cpp
    src/Text/TextComponent.cpp
    src/Text/TextAPI.cpp)

add_library(SpatialUIEngine STATIC ${SPATIALUI_SOURCES})
target_include_directories(SpatialUIEngine PUBLIC include)
target_compile_definitions(SpatialUIEngine PUBLIC
    GLFW_INCLUDE_NONE
    GLM_FORCE_DEPTH_ZERO_TO_ONE
    GLM_FORCE_RADIANS
    VMA_STATIC_VULKAN_FUNCTIONS=0
    VMA_DYNAMIC_VULKAN_FUNCTIONS=1)
target_link_libraries(SpatialUIEngine PUBLIC
    Vulkan::Vulkan
    glfw
    glm::glm
    GPUOpen::VulkanMemoryAllocator
    Freetype::Freetype
    harfbuzz::harfbuzz)

if(MSVC)
    target_compile_options(SpatialUIEngine PRIVATE /W4 /permissive- /EHsc)
else()
    target_compile_options(SpatialUIEngine PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wno-missing-field-initializers)
endif()

add_executable(SpatialUI src/main.cpp)
target_link_libraries(SpatialUI PRIVATE SpatialUIEngine)
set_target_properties(SpatialUI PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

set(UI_TESTS UI1 UI2 UI3 UI4 UI5 TextTest)
foreach(UI_TEST IN LISTS UI_TESTS)
    add_executable(${UI_TEST} test/${UI_TEST}.cpp)
    target_link_libraries(${UI_TEST} PRIVATE SpatialUIEngine)
    set_target_properties(${UI_TEST} PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

endforeach()

set(SHADER_DIR "${CMAKE_SOURCE_DIR}/shaders")
set(SHADER_OUT "${CMAKE_BINARY_DIR}/shaders")
file(MAKE_DIRECTORY "${SHADER_OUT}")

set(SHADER_SOURCES
    "${SHADER_DIR}/triangle.vert"
    "${SHADER_DIR}/triangle.frag"
    "${SHADER_DIR}/rectrot.vert"
    "${SHADER_DIR}/rectrot.frag"
    "${SHADER_DIR}/text.vert"
    "${SHADER_DIR}/text.frag")
set(SHADER_OUTPUTS "")
foreach(SHADER IN LISTS SHADER_SOURCES)
    get_filename_component(SHADER_NAME "${SHADER}" NAME)
    set(SPV "${SHADER_OUT}/${SHADER_NAME}.spv")
    add_custom_command(
        OUTPUT "${SPV}"
        COMMAND "${GLSLC}" "${SHADER}" -o "${SPV}" --target-env=vulkan1.3
        DEPENDS "${SHADER}"
        COMMENT "Compiling ${SHADER_NAME}")
    list(APPEND SHADER_OUTPUTS "${SPV}")
endforeach()
add_custom_target(shaders DEPENDS ${SHADER_OUTPUTS})
add_dependencies(SpatialUIEngine shaders)

# Legacy demos share one output folder. Stage shaders once before any of
# those executables are linked; parallel per-executable copies race.
add_custom_target(SpatialUIEngineAssets
    COMMAND "${CMAKE_COMMAND}" -E copy_directory "${SHADER_OUT}" "$<TARGET_FILE_DIR:SpatialUI>/shaders"
    VERBATIM)
add_dependencies(SpatialUIEngineAssets shaders)
foreach(EXE IN ITEMS SpatialUI ${UI_TESTS})
    add_dependencies(${EXE} SpatialUIEngineAssets)
endforeach()

endif() # SPATIALUI_BUILD_ENGINE
