#include "HeatTransfer/SimulationRunner/Simulation.h"

#include <tracy/Tracy.hpp>

#include "HeatTransfer/Solver/MultigridPreconditionedConjugateGradientSolver.h"

namespace HeatTransfer::SimulationRunner
{
    Simulation::Simulation(std::shared_ptr<SimulationConfig> config)
        : _parameters(config->Parameters)
        , _materialProperties(config->MaterialProperties)
        , _boundaryConditions(config->BoundaryConditions)
        , _initialConditions(config->InitialConditions)
        , _partGeometry(config->PartGeometry)
        , _solver(std::make_shared<Solver::MultigridPreconditionedConjugateGradientSolver>(
              _parameters,
              _materialProperties,
              _boundaryConditions,
              _initialConditions,
              _partGeometry))
    {
    }

    void Simulation::Run(std::stop_token stopToken, std::function<void()> onTimeStep)
    {
        ZoneScoped;

        if (_initialConditions.has_value())
            _solver->ComputeTransientSimulation(stopToken, onTimeStep);
        else
            _solver->ComputeSteadyStateSimulation(stopToken);
    }

    int Simulation::GetCurrentIteration() const
    {
        return _solver->GetCurrentIteration();
    }

    int Simulation::GetCurrentTimeStep() const
    {
        return _solver->GetCurrentTimeStep();
    }

    void Simulation::Print()
    {
        if (_initialConditions.has_value())
            _solver->PrintTimeSteps();
        else
            _solver->PrintResidual();
    }

    std::shared_ptr<SimulationOutput> Simulation::GetOutput()
    {
        auto temperatureTensor = _solver->GetTemperatureTensor();
        const auto& temperatureSnapshots = _solver->GetTemperatureSnapshots();
        const auto& errorMetrics = _solver->GetErrorMetrics();

        auto residualTensor = _solver->GetResidualTensor();
        const auto& residualSnapshots = _solver->GetResidualSnapshots();
        const auto& residualMetrics = _solver->GetResidualMetrics();

        auto solidMask = _solver->GetSolidMask();
        auto pointMask = _solver->GetPointMask();

        int snapshotStride = _solver->GetSnapshotStride();
        bool isConverged = _solver->IsConverged();

        return std::make_shared<SimulationOutput>(temperatureTensor,
                                                  temperatureSnapshots,
                                                  errorMetrics,
                                                  residualTensor,
                                                  residualSnapshots,
                                                  residualMetrics,
                                                  solidMask,
                                                  pointMask,
                                                  snapshotStride,
                                                  isConverged);
    }
}
