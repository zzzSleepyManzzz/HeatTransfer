cmake_minimum_required(VERSION 3.20)

project(HeatTransfer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Eigen3 REQUIRED)
find_package(glfw3 REQUIRED)
find_package(glad REQUIRED)
find_package(imgui REQUIRED)
find_package(implot REQUIRED)
find_package(Tracy REQUIRED)

add_compile_definitions(TRACY_ENABLE)

add_library(CompilerWarnings INTERFACE)
target_compile_options(CompilerWarnings INTERFACE
    -Wall
    -Wextra
    -Wpedantic
    -Wshadow
    -Wconversion
    -Wnon-virtual-dtor
    -Woverloaded-virtual
    -Wno-missing-field-initializers
    -Werror
)

add_subdirectory(libs/Core)
add_subdirectory(libs/IO)
add_subdirectory(libs/SimulationRunner)
add_subdirectory(libs/Solver)
add_subdirectory(libs/Visualisation)
add_subdirectory(libs/Orchestration)

add_subdirectory(apps/HeatTransferSteadyStateRunner)
add_subdirectory(apps/HeatTransferTransientRunner)
add_subdirectory(apps/HeatTransferApp)

enable_testing()
add_subdirectory(tests)
