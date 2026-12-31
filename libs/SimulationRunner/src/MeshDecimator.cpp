#include "HeatTransfer/SimulationRunner/MeshDecimator.h"

#include <algorithm>

#include <meshoptimizer.h>
#include <tracy/Tracy.hpp>

namespace HeatTransfer::SimulationRunner
{
    std::vector<Core::Triangle>
    MeshDecimator::Decimate(const std::vector<Core::Triangle>& triangles)
    {
        ZoneScoped;

        if ((int)triangles.size() <= MAX_TRIANGLES)
            return triangles;

        const auto cornerPositions = BuildCornerPositions(triangles);
        const auto vertexIndices = BuildVertexIndices(cornerPositions);
        const auto vertexPositions = BuildVertexPositions(cornerPositions, vertexIndices);
        const auto simplifiedVertexIndices = Simplify(vertexPositions, vertexIndices);

        return BuildTriangles(vertexPositions, simplifiedVertexIndices);
    }

    std::vector<Eigen::Vector3f>
    MeshDecimator::BuildCornerPositions(const std::vector<Core::Triangle>& triangles)
    {
        std::vector<Eigen::Vector3f> cornerPositions;
        cornerPositions.reserve(3 * triangles.size());

        for (const auto& triangle : triangles)
        {
            for (const auto& corner : triangle.Vertices)
            {
                cornerPositions.push_back(corner.cast<float>());
            }
        }

        return cornerPositions;
    }

    std::vector<unsigned int>
    MeshDecimator::BuildVertexIndices(const std::vector<Eigen::Vector3f>& cornerPositions)
    {
        // Map corner position to unique vertex index
        // e.g. cornerPositions: [A, B, C, A, B, D] -> vertexIndices: [0, 1, 2, 0, 1, 3]

        auto vertexIndices = std::vector<unsigned int>(cornerPositions.size());

        meshopt_generateVertexRemap(vertexIndices.data(),
                                    nullptr,
                                    cornerPositions.size(),
                                    cornerPositions.data(),
                                    cornerPositions.size(),
                                    sizeof(Eigen::Vector3f));

        return vertexIndices;
    }

    std::vector<Eigen::Vector3f>
    MeshDecimator::BuildVertexPositions(const std::vector<Eigen::Vector3f>& cornerPositions,
                                        const std::vector<unsigned int>& vertexIndices)
    {
        const unsigned int numVertices = std::ranges::max(vertexIndices) + 1;

        auto vertexPositions = std::vector<Eigen::Vector3f>(numVertices);

        for (std::size_t cornerIndex = 0; cornerIndex < cornerPositions.size(); cornerIndex++)
        {
            const unsigned int vertexIndex = vertexIndices[cornerIndex];
            const Eigen::Vector3f& cornerPosition = cornerPositions[cornerIndex];
            vertexPositions[vertexIndex] = cornerPosition;
        }

        return vertexPositions;
    }

    std::vector<unsigned int>
    MeshDecimator::Simplify(const std::vector<Eigen::Vector3f>& vertexPositions,
                            const std::vector<unsigned int>& vertexIndices)
    {
        auto simplifiedVertexIndices = std::vector<unsigned int>(vertexIndices.size());

        const std::size_t numSimplifiedIndices = meshopt_simplify(simplifiedVertexIndices.data(),
                                                                  vertexIndices.data(),
                                                                  vertexIndices.size(),
                                                                  vertexPositions[0].data(),
                                                                  vertexPositions.size(),
                                                                  sizeof(Eigen::Vector3f),
                                                                  3 * MAX_TRIANGLES,
                                                                  MAX_RELATIVE_ERROR,
                                                                  meshopt_SimplifyLockBorder,
                                                                  nullptr);

        simplifiedVertexIndices.resize(numSimplifiedIndices);

        return simplifiedVertexIndices;
    }

    std::vector<Core::Triangle>
    MeshDecimator::BuildTriangles(const std::vector<Eigen::Vector3f>& vertexPositions,
                                  const std::vector<unsigned int>& vertexIndices)
    {
        auto triangles = std::vector<Core::Triangle>(vertexIndices.size() / 3);

        for (std::size_t t = 0; t < triangles.size(); t++)
        {
            for (std::size_t corner = 0; corner < 3; corner++)
            {
                const unsigned int vertexIndex = vertexIndices[3 * t + corner];
                const Eigen::Vector3f& vertexPosition = vertexPositions[vertexIndex];
                triangles[t].Vertices[corner] = vertexPosition.cast<double>();
            }
        }

        return triangles;
    }
}
