#pragma once

#include <vector>

#include "HeatTransfer/Core/BoundaryConditions.h"
#include "HeatTransfer/Core/MaterialProperties.h"
#include "HeatTransfer/Core/SimulationParameters.h"
#include "HeatTransfer/Core/Tensor3d.h"
#include "HeatTransfer/Core/Triangle.h"

#include "HeatTransfer/Solver/Discretisation/SurfaceTerms.h"
#include "HeatTransfer/Solver/Discretisation/SystemMatrix.h"

namespace HeatTransfer::Solver
{
    class DiscreteProblem
    {
    public:
        DiscreteProblem(const Core::SimulationParameters& parameters,
                        const Core::MaterialProperties& materialProperties,
                        const Core::BoundaryConditions& boundaryConditions,
                        Core::Tensor3d solidMask,
                        const std::vector<Core::Triangle>& partGeometry);

        const Core::Tensor3d& GetFixedTemperatureMask() const;
        const Core::Tensor3d& GetSurfaceConductance() const;
        double BuildInverseFourierNumber() const;
        Core::Tensor3d BuildSteadyStateRhs() const;
        Core::Tensor3d BuildHeatCapacity() const;

        void ApplyFixedTemperatures(Core::Tensor3d& temperature) const;

    private:
        Core::SimulationParameters _parameters;
        Core::MaterialProperties _materialProperties;
        Core::Tensor3d _solidMask;
        SurfaceTerms _surfaceTerms;

        bool HasFixedTemperature(Eigen::Index i, Eigen::Index j, Eigen::Index k) const;

        double FixedTemperature(Eigen::Index i, Eigen::Index j, Eigen::Index k) const;
    };
}
