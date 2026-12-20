#pragma once

#include <array>
#include <optional>
#include <vector>

#include "HeatTransfer/Core/BoundaryConditions.h"
#include "HeatTransfer/Core/Faces.h"
#include "HeatTransfer/Core/MaterialProperties.h"
#include "HeatTransfer/Core/SimulationParameters.h"
#include "HeatTransfer/Core/Tensor3d.h"
#include "HeatTransfer/Core/Triangle.h"

#include "HeatTransfer/Solver/Discretisation/SurfaceTerms.h"
#include "HeatTransfer/Solver/Discretisation/SystemMatrix.h"

namespace HeatTransfer::Solver
{
    class Geometry
    {
    public:
        Geometry(const Core::SimulationParameters& parameters,
                 const Core::MaterialProperties& materialProperties,
                 const Core::BoundaryConditions& boundaryConditions,
                 Core::Tensor3d solidMask,
                 const std::optional<std::vector<Core::Triangle>>& partGeometry = std::nullopt);

        Core::Tensor3d BuildFixedTemperatureMask() const;
        Core::Tensor3d BuildSurfaceConductance() const;
        double BuildInverseFourierNumber() const;
        Core::Tensor3d BuildSteadyStateRhs() const;
        Core::Tensor3d BuildHeatCapacity() const;

        void ApplyFixedTemperatures(Core::Tensor3d& temperature) const;

    private:
        using BiotNumbers = std::array<double, Core::Faces::ALL.size()>;

        Core::SimulationParameters _parameters;
        Core::MaterialProperties _materialProperties;
        Core::BoundaryConditions _boundaryConditions;
        Core::Tensor3d::Dimensions _dimensions;
        Core::Tensor3d _solidMask;
        std::optional<SurfaceTerms> _surfaceTerms;

        bool HasFixedTemperature(Eigen::Index i, Eigen::Index j, Eigen::Index k) const;

        bool IsInsideLetter(const Core::LetterPatch& letter,
                            Eigen::Index i,
                            Eigen::Index j,
                            Eigen::Index k) const;

        bool IsOnFixedFace(Core::Face face, Eigen::Index i, Eigen::Index j, Eigen::Index k) const;

        double FixedTemperature(Eigen::Index i, Eigen::Index j, Eigen::Index k) const;

        BiotNumbers BuildBiotNumbers() const;
    };
}
