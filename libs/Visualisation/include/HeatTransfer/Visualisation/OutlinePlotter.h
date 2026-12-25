#pragma once

#include <vector>

#include <Eigen/Dense>
#include <imgui.h>

#include "HeatTransfer/Visualisation/PartData.h"
#include "HeatTransfer/Visualisation/PartOutline.h"

namespace HeatTransfer::Visualisation
{
    class OutlinePlotter
    {
    public:
        OutlinePlotter() = delete;

        static void Plot(const PartData& partData, double gridSpacing);

    private:
        static constexpr float OUTLINE_WIDTH = 2.0f;
        static constexpr double OUTLINE_LIFT = 0.4;
        static constexpr ImVec4 OUTLINE_COLOUR = {0.07f, 0.08f, 0.09f, 1.0f};

        static std::vector<Eigen::Vector3d> BuildOutlinePoints(const PartData& partData,
                                                               double gridSpacing);
        static Eigen::Vector3d GetDirectionTowardsCamera();
        static bool FacesCamera(const PartOutline& outline, const Eigen::Vector3d& towardsCamera);
        static std::vector<Eigen::Vector3d>
        CutIntoPieces(const Eigen::Vector3d& start, const Eigen::Vector3d& end, double maxLength);
    };
}
