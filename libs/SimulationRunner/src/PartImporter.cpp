#include "HeatTransfer/SimulationRunner/PartImporter.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

#include <tracy/Tracy.hpp>

#include "HeatTransfer/IO/StlReader.h"
#include "HeatTransfer/SimulationRunner/MeshDecimator.h"

namespace HeatTransfer::SimulationRunner
{
    std::vector<Core::Triangle> PartImporter::Import(const std::filesystem::path& path,
                                                     double metresPerUnit)
    {
        ZoneScoped;

        auto triangles = MeshDecimator::Decimate(IO::StlReader::Read(path));

        Eigen::Vector3d corner = triangles[0].Vertices[0];

        for (const auto& triangle : triangles)
        {
            for (const auto& vertex : triangle.Vertices)
            {
                corner = corner.cwiseMin(vertex); // Min x, y and z of all vertices
            }
        }

        for (auto& triangle : triangles)
        {
            for (auto& vertex : triangle.Vertices)
            {
                vertex = (vertex - corner) * metresPerUnit;
            }
        }

        return triangles;
    }

    Core::SimulationParameters
    PartImporter::FitGridToPart(const std::vector<Core::Triangle>& partGeometry,
                                int cellsAlongLongestSide,
                                Core::SimulationParameters parameters)
    {
        Eigen::Vector3d size = Eigen::Vector3d::Zero();

        for (const auto& triangle : partGeometry)
        {
            for (const auto& vertex : triangle.Vertices)
            {
                size = size.cwiseMax(vertex); // Max x, y and z of all vertices
            }
        }

        if (size.maxCoeff() <= 0.0)
            throw std::runtime_error("Part has no size");

        const double gridSpacing = size.maxCoeff() / cellsAlongLongestSide;

        parameters.Columns = CountPoints(size.x(), gridSpacing);
        parameters.Rows = CountPoints(size.y(), gridSpacing);
        parameters.Layers = CountPoints(size.z(), gridSpacing);
        parameters.GridSpacing = gridSpacing;

        return parameters;
    }

    int PartImporter::CountPoints(double length, double gridSpacing)
    {
        return std::max(MIN_POINTS, (int)std::lround(length / gridSpacing) + 1);
    }
}
