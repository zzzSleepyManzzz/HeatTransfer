#pragma once

#include <array>
#include <atomic>
#include <cmath>
#include <format>
#include <functional>
#include <iostream>
#include <memory>
#include <optional>
#include <stop_token>
#include <vector>

#include "HeatTransfer/Core/BoundaryConditions.h"
#include "HeatTransfer/Core/ErrorMetric.h"
#include "HeatTransfer/Core/InitialConditions.h"
#include "HeatTransfer/Core/MaterialProperties.h"
#include "HeatTransfer/Core/ResidualMetric.h"
#include "HeatTransfer/Core/SimulationParameters.h"
#include "HeatTransfer/Core/Tensor3d.h"
#include "HeatTransfer/Core/TimeStepMetric.h"
#include "HeatTransfer/Core/Triangle.h"

#include "HeatTransfer/Solver/Discretisation/SystemMatrix.h"

namespace HeatTransfer::Solver
{
    class ISolver
    {
    public:
        ISolver() = delete;
        virtual ~ISolver() = default;

        void ComputeSteadyStateSimulation(std::stop_token stopToken = {});
        void ComputeTransientSimulation(std::stop_token stopToken = {},
                                        std::function<void()> onTimeStep = {});
        void PrintResidual();
        void PrintTimeSteps();

        bool IsConverged();

        int GetCurrentIteration() const;
        int GetCurrentTimeStep() const;

        const std::vector<std::shared_ptr<Core::ErrorMetric>>& GetErrorMetrics();
        const std::vector<std::shared_ptr<Core::ResidualMetric>>& GetResidualMetrics();

        std::shared_ptr<Core::Tensor3d> GetTemperatureTensor();
        std::shared_ptr<Core::Tensor3d> GetResidualTensor();
        std::shared_ptr<Core::Tensor3d> GetSolidMask();
        std::shared_ptr<Core::Tensor3d> GetPointMask();

        const std::vector<std::shared_ptr<Core::Tensor3d>>& GetTemperatureSnapshots();
        const std::vector<std::shared_ptr<Core::Tensor3d>>& GetResidualSnapshots();
        int GetSnapshotStride();

    protected:
        static constexpr Eigen::Index SNAPSHOT_POINTS = 125000; // 50 x 50 x 50 points

        Core::SimulationParameters _parameters;
        Core::MaterialProperties _materialProperties;
        Core::BoundaryConditions _boundaryConditions;
        std::optional<Core::InitialConditions> _initialConditions;
        std::vector<Core::Triangle> _partGeometry;
        std::vector<std::shared_ptr<Core::ErrorMetric>> _errorMetrics;
        std::vector<std::shared_ptr<Core::ResidualMetric>> _residualMetrics;
        std::vector<std::shared_ptr<Core::TimeStepMetric>> _timeStepMetrics;
        std::shared_ptr<Core::Tensor3d> _temperatureTensor;
        std::shared_ptr<Core::Tensor3d> _residualTensor;
        std::shared_ptr<Core::Tensor3d> _solidMask;
        std::shared_ptr<Core::Tensor3d> _pointMask;
        std::vector<std::shared_ptr<Core::Tensor3d>> _temperatureSnapshots;
        std::vector<std::shared_ptr<Core::Tensor3d>> _residualSnapshots;
        int _snapshotStride;

        std::shared_ptr<SystemMatrix> _system;
        Core::Tensor3d _rhs;

        std::atomic<int> _currentIteration = 0;
        std::atomic<int> _currentTimeStep = 0;

        ISolver(const Core::SimulationParameters& parameters,
                const Core::MaterialProperties& materialProperties,
                const Core::BoundaryConditions& boundaryConditions,
                const std::optional<Core::InitialConditions>& initialConditions,
                const std::vector<Core::Triangle>& partGeometry);

        Core::Tensor3d BuildSolidMask() const;

        void StoreSnapshot();

        void IterateTemperature(std::stop_token stopToken);

        void UpdateResidualTensor();

        static std::array<double, 3> ComputeMaxMeanRMS(const Core::Tensor3d& matrix,
                                                       double numPartPoints);

        virtual void Initialise() = 0;
        virtual void Iterate() = 0;
    };
}
