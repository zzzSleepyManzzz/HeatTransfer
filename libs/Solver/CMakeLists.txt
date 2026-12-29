find_package(OpenMP REQUIRED)
find_package(libigl REQUIRED)

add_library(Solver
    src/ISolver.cpp
    src/Discretisation/Stencil.cpp
    src/Discretisation/DiscreteProblem.cpp
    src/Discretisation/SurfaceMapper.cpp
    src/Discretisation/SystemMatrix.cpp
    src/Discretisation/Voxeliser.cpp
    src/MultigridPreconditioner.cpp
    src/MultigridPreconditionedConjugateGradientSolver.cpp
    src/Smoothers/Jacobi.cpp
    src/Smoothers/GaussSeidel.cpp
    src/Smoothers/SuccessiveOverRelaxation.cpp
    src/Smoothers/RedBlackSOR.cpp
    src/Smoothers/SmootherFactory.cpp
)

set_source_files_properties(src/Discretisation/Voxeliser.cpp
    PROPERTIES COMPILE_OPTIONS "$<$<CXX_COMPILER_ID:GNU>:-Wno-maybe-uninitialized>"
)

target_include_directories(Solver
    PUBLIC include
)

target_link_libraries(Solver
    PUBLIC Core
    PUBLIC Eigen3::Eigen
    PRIVATE OpenMP::OpenMP_CXX
    PRIVATE igl::core

    PRIVATE Tracy::TracyClient
    PRIVATE CompilerWarnings
)

add_library(HeatTransfer::Solver ALIAS Solver)
