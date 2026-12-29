#pragma once

#include <Eigen/Dense>

namespace HeatTransfer::Visualisation
{
    struct PartOutline
    {
        Eigen::Vector3d Start;
        Eigen::Vector3d End;

        Eigen::Vector3d FirstNormal;
        Eigen::Vector3d SecondNormal;
    };
}
