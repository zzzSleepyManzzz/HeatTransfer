add_library(Core
    src/BoundaryConditions.cpp
    src/InitialConditions.cpp
    src/MaterialProperties.cpp
    src/SimulationParameters.cpp
    src/SurfaceCondition.cpp
    src/Tensor3dMapper.cpp
    src/Tensor3dSampler.cpp
    src/Tensor3dStatistics.cpp
)

target_include_directories(Core
    PUBLIC include
)

target_link_libraries(Core
    PUBLIC Eigen3::Eigen

    PRIVATE CompilerWarnings
)

add_library(HeatTransfer::Core ALIAS Core)
