#pragma once

#include <functional>
#include <memory>
#include <optional>
#include <stop_token>
#include <vector>

#include "HeatTransfer/Core/BoundaryConditions.h"
#include "HeatTransfer/Core/InitialConditions.h"
#include "HeatTransfer/Core/MaterialProperties.h"
#include "HeatTransfer/Core/SimulationParameters.h"
#include "HeatTransfer/Core/Triangle.h"

#include "HeatTransfer/SimulationRunner/SimulationConfig.h"
#include "HeatTransfer/SimulationRunner/SimulationOutput.h"

namespace HeatTransfer::Solver
{
    class ISolver;
}

namespace HeatTransfer::SimulationRunner
{
    class Simulation
    {
    public:
        Simulation(std::shared_ptr<SimulationConfig> config);
        void Run(std::stop_token stopToken = {}, std::function<void()> onTimeStep = {});
        void Print();
        int GetCurrentIteration() const;
        int GetCurrentTimeStep() const;

        std::shared_ptr<SimulationOutput> GetOutput();

    private:
        Core::SimulationParameters _parameters;
        Core::MaterialProperties _materialProperties;
        Core::BoundaryConditions _boundaryCondition;
        std::optional<Core::InitialConditions> _initialConditions;
        std::optional<std::vector<Core::Triangle>> _partGeometry;
        std::shared_ptr<Solver::ISolver> _solver;
    };
}