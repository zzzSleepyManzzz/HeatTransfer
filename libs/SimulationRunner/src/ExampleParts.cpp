#include "HeatTransfer/SimulationRunner/ExampleParts.h"

#include <algorithm>

#include "HeatTransfer/SimulationRunner/PartImporter.h"
#include "HeatTransfer/SimulationRunner/SurfaceSplitter.h"

namespace HeatTransfer::SimulationRunner
{
    std::vector<std::filesystem::path> ExampleParts::FindPaths()
    {
        std::vector<std::filesystem::path> paths;

        for (const auto& entry : std::filesystem::directory_iterator(EXAMPLE_PARTS_DIR))
        {
            if (entry.path().extension() == ".stl")
            {
                paths.push_back(entry.path());
            }
        }

        std::ranges::sort(paths);

        return paths;
    }

    std::filesystem::path ExampleParts::GetDefaultPath()
    {
        return std::filesystem::path(EXAMPLE_PARTS_DIR) / DEFAULT_PART;
    }

    SimulationConfig ExampleParts::CreateDefaultConfig()
    {
        const auto partGeometry = PartImporter::Import(GetDefaultPath(), METRES_PER_MILLIMETRE);

        const auto parameters = PartImporter::FitGridToPart(
            partGeometry, CELLS_ALONG_LONGEST_SIDE, Core::SimulationParameters::Default());

        return {.Parameters = parameters,
                .MaterialProperties = Core::MaterialProperties::Default(),
                .BoundaryConditions = BuildHotBase(partGeometry),
                .PartGeometry = partGeometry};
    }

    Core::BoundaryConditions
    ExampleParts::BuildHotBase(const std::vector<Core::Triangle>& partGeometry)
    {
        const auto surfaceIds =
            SurfaceSplitter::Split(partGeometry, SurfaceSplitter::DEFAULT_SPLIT_ANGLE_DEGREES);

        const int numSurfaces = std::ranges::max(surfaceIds) + 1;

        Core::BoundaryConditions boundaryConditions{
            .SurfaceIds = surfaceIds,
            .SurfaceConditions = std::vector(numSurfaces, Core::SurfaceCondition::Default())};

        boundaryConditions.SurfaceConditions[BASE_SURFACE_ID] =
            Core::SurfaceCondition::FixedTemperature(BASE_TEMPERATURE);

        return boundaryConditions;
    }
}
