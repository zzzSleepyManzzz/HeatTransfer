find_package(Threads REQUIRED)

add_library(SimulationRunner
    src/AsyncSimulation.cpp
    src/PartImporter.cpp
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
)

add_library(HeatTransfer::SimulationRunner ALIAS SimulationRunner)
