cmake_minimum_required(VERSION 3.25)

# Find vcpkg: VCPKG_ROOT first, otherwise the one bundled with Visual Studio
if(NOT CMAKE_TOOLCHAIN_FILE)
    foreach(root "$ENV{VCPKG_ROOT}" "$ENV{VSINSTALLDIR}/VC/vcpkg")
        file(TO_CMAKE_PATH "${root}/scripts/buildsystems/vcpkg.cmake" candidate)
        if(EXISTS "${candidate}")
            set(CMAKE_TOOLCHAIN_FILE "${candidate}" CACHE FILEPATH "")
            break()
        endif()
    endforeach()
    if(NOT CMAKE_TOOLCHAIN_FILE)
        message(FATAL_ERROR "vcpkg not found: set VCPKG_ROOT or use the Visual Studio developer prompt")
    endif()
endif()

project(BlackHoleRenderer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(glfw3 CONFIG REQUIRED)
find_package(glad CONFIG REQUIRED)
find_package(glm CONFIG REQUIRED)
find_package(imgui CONFIG REQUIRED)

if(MSVC)
    add_compile_options(/utf-8 /W4)
endif()

# Physics without OpenGL, shared with the tests
add_library(physics STATIC
    src/black_hole.h
    src/ray.h src/ray.cpp
    src/scene.h src/scene.cpp)
target_include_directories(physics PUBLIC src)
target_link_libraries(physics PUBLIC glm::glm)

add_executable(blackhole
    src/main.cpp
    src/engine.h src/engine.cpp
    src/benchmark.cpp
    src/gl_util.h src/gl_util.cpp
    src/presets.h
    src/renderer.h src/renderer.cpp
    src/view3d.h src/view3d.cpp)
target_link_libraries(blackhole PRIVATE physics glfw glad::glad imgui::imgui)

# Copies the shaders next to the executable on every build
add_custom_target(shaders
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/shaders" "$<TARGET_FILE_DIR:blackhole>/shaders")
add_dependencies(blackhole shaders)

enable_testing()
add_executable(physics_tests tests/physics_tests.cpp)
target_link_libraries(physics_tests PRIVATE physics)
add_test(NAME physics COMMAND physics_tests)
