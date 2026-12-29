#pragma once

#include <memory>

#include "HeatTransfer/Solver/ISolver.h"
#include "HeatTransfer/Solver/MultigridPreconditioner.h"

namespace HeatTransfer::Solver
{
    class MultigridPreconditionedConjugateGradientSolver : public ISolver
    {
    public:
        MultigridPreconditionedConjugateGradientSolver(
            const Core::SimulationParameters& parameters,
            const Core::MaterialProperties& materialProperties,
            const Core::BoundaryConditions& boundaryConditions,
            const std::optional<Core::InitialConditions>& initialConditions,
            const std::vector<Core::Triangle>& partGeometry);

        virtual ~MultigridPreconditionedConjugateGradientSolver() = default;

    private:
        std::shared_ptr<MultigridPreconditioner> _preconditioner;
        std::shared_ptr<SystemMatrix> _levelsSystem;

        Core::Tensor3d _gradient;                // grad f_k
        Core::Tensor3d _preconditionedGradient;  // d_k = B * grad f_k
        Core::Tensor3d _searchDirection;         // s_k
        double _gradientDotPreconditioned = 0.0; // grad f_k^T * d_k

        void Iterate() override;

        void Initialise() override;
        void InitialiseConjugateGradientVariables();
        void UpdateTemperature(double alpha);
        void UpdateGradient(double alpha, const Core::Tensor3d& Hs);
        void PreconditionGradient();
        void UpdateSearchDirection(double beta);

        double Dot(const Core::Tensor3d& a, const Core::Tensor3d& b);
    };
}
