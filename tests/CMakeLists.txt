find_package(Catch2 REQUIRED)

# Unit tests
add_executable(unit_tests
    unit/SmootherFactory_Test.cpp
    unit/Tensor3dSampler_Test.cpp
    unit/DiscreteProblem_Test.cpp
    unit/SystemMatrix_Test.cpp
    unit/StlReader_Test.cpp
    unit/VtkWriter_Test.cpp
    unit/Voxeliser_Test.cpp
    unit/SurfaceSplitter_Test.cpp
    unit/SurfaceMapper_Test.cpp
)

target_include_directories(unit_tests
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(unit_tests
    PRIVATE Catch2::Catch2WithMain
    HeatTransfer::Core
    HeatTransfer::IO
    HeatTransfer::Solver
    HeatTransfer::SimulationRunner
    CompilerWarnings
)

# Integration tests
add_executable(integration_tests
    integration/JacobiMethod_Test.cpp
    integration/GaussSeidelMethod_Test.cpp
    integration/SuccessiveOverRelaxation_Test.cpp
    integration/RedBlackSOR_Test.cpp
    integration/SolverRelativePerformance_Test.cpp
    integration/TransientSimulation_Test.cpp
    integration/SurfaceBoundaryConditions_Test.cpp
)

target_include_directories(integration_tests
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(integration_tests
    PRIVATE Catch2::Catch2WithMain
    HeatTransfer::Core
    HeatTransfer::Solver
    HeatTransfer::SimulationRunner
    CompilerWarnings
)

add_test(NAME UnitTests COMMAND unit_tests)
add_test(NAME IntegrationTests COMMAND integration_tests)
