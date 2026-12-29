find_package(Threads REQUIRED)

add_library(SimulationRunner
    src/AsyncSimulation.cpp
    src/ExampleParts.cpp
    src/PartImporter.cpp
    src/ResultExporter.cpp
    src/Simulation.cpp
    src/SurfaceSplitter.cpp
)

target_include_directories(SimulationRunner
    PUBLIC include
)

target_link_libraries(SimulationRunner
    PUBLIC Core

    PUBLIC Threads::Threads

    PRIVATE IO
    PRIVATE Solver
    PRIVATE Tracy::TracyClient
    PRIVATE CompilerWarnings
)

target_compile_definitions(SimulationRunner
    PRIVATE EXAMPLE_PARTS_DIR="${PROJECT_SOURCE_DIR}/assets/parts"
)

add_library(HeatTransfer::SimulationRunner ALIAS SimulationRunner)
