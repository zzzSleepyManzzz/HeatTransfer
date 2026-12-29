#pragma once

#include <functional>
#include <memory>
#include <optional>
#include <vector>

#include "HeatTransfer/Core/BoundaryConditions.h"
#include "HeatTransfer/Core/InitialConditions.h"
#include "HeatTransfer/Core/MaterialProperties.h"
#include "HeatTransfer/Core/SimulationParameters.h"
#include "HeatTransfer/Core/SurfaceCondition.h"
#include "HeatTransfer/Core/Tensor3d.h"
#include "HeatTransfer/Core/Triangle.h"

#include "HeatTransfer/Solver/MultigridPreconditionedConjugateGradientSolver.h"

namespace HeatTransfer::Tests
{
    class TestBox
    {
    public:
        TestBox() = delete;

        static std::vector<Core::Triangle>
        BuildTriangles(const Core::SimulationParameters& parameters);

        static Core::BoundaryConditions
        BuildBoundaryConditions(const Core::SurfaceCondition& left,
                                const Core::SurfaceCondition& right,
                                const Core::SurfaceCondition& otherSides);

        static std::shared_ptr<Solver::MultigridPreconditionedConjugateGradientSolver>
        BuildSolver(const Core::SimulationParameters& parameters,
                    const Core::MaterialProperties& materialProperties,
                    const Core::BoundaryConditions& boundaryConditions,
                    const std::optional<Core::InitialConditions>& initialConditions = std::nullopt);

        static Core::Tensor3d
        BuildTemperatureAlongLength(const Core::SimulationParameters& parameters,
                                    const std::function<double(double)>& temperatureAt);
    };
}
