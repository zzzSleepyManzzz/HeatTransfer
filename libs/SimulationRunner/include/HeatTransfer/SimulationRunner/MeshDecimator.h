#pragma once

#include <vector>

#include "HeatTransfer/Core/Triangle.h"

namespace HeatTransfer::SimulationRunner
{
    class MeshDecimator
    {
    public:
        static constexpr int MAX_TRIANGLES = 30000;

        MeshDecimator() = delete;

        static std::vector<Core::Triangle> Decimate(const std::vector<Core::Triangle>& triangles);

    private:
        static constexpr float MAX_RELATIVE_ERROR = 1.0f;

        static std::vector<Eigen::Vector3f>
        BuildCornerPositions(const std::vector<Core::Triangle>& triangles);

        static std::vector<unsigned int>
        BuildVertexIndices(const std::vector<Eigen::Vector3f>& cornerPositions);

        static std::vector<Eigen::Vector3f>
        BuildVertexPositions(const std::vector<Eigen::Vector3f>& cornerPositions,
                             const std::vector<unsigned int>& vertexIndices);

        static std::vector<unsigned int>
        Simplify(const std::vector<Eigen::Vector3f>& vertexPositions,
                 const std::vector<unsigned int>& vertexIndices);

        static std::vector<Core::Triangle>
        BuildTriangles(const std::vector<Eigen::Vector3f>& vertexPositions,
                       const std::vector<unsigned int>& vertexIndices);
    };
}
