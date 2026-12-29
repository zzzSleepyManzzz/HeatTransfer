#include <catch2/catch_all.hpp>

#include <cmath>
#include <numbers>
#include <set>
#include <vector>

#include "HeatTransfer/Core/Triangle.h"

#include "HeatTransfer/SimulationRunner/SurfaceSplitter.h"

namespace HeatTransfer::Tests
{
    TEST_CASE("Surface splitter should group triangles into surfaces")
    {
        using HeatTransfer::Core::Triangle;
        using HeatTransfer::SimulationRunner::SurfaceSplitter;

        auto strip = [](int numPanels, double bendDegrees)
        {
            const Eigen::Vector3d width = {0.0, 1.0, 0.0};
            Eigen::Vector3d start = {0.0, 0.0, 0.0};

            std::vector<Triangle> triangles;

            for (int panel = 0; panel < numPanels; panel++)
            {
                const double angle = panel * bendDegrees * std::numbers::pi / 180.0;
                const Eigen::Vector3d end =
                    start + Eigen::Vector3d(std::cos(angle), 0.0, std::sin(angle));

                triangles.push_back({{start, end, end + width}});
                triangles.push_back({{start, end + width, start + width}});

                start = end;
            }

            return triangles;
        };

        SECTION("Bends sharper than the split angle separate surfaces")
        {
            const auto surfaceIds = SurfaceSplitter::Split(strip(4, 40.0), 30.0);

            REQUIRE(std::set<int>(surfaceIds.begin(), surfaceIds.end()).size() == 4);

            for (int panel = 0; panel < 4; panel++)
            {
                REQUIRE(surfaceIds[2 * panel] == surfaceIds[2 * panel + 1]);
            }
        }

        SECTION("Gentle bends are one surface, even if they add up to a sharp turn")
        {
            const auto surfaceIds = SurfaceSplitter::Split(strip(4, 40.0), 50.0);

            REQUIRE(surfaceIds == std::vector<int>{0, 0, 0, 0, 0, 0, 0, 0});
        }

        SECTION("Panels that don't touch are separate surfaces")
        {
            auto triangles = strip(3, 0.0);
            triangles.erase(triangles.begin() + 2, triangles.begin() + 4); // Middle panel

            const auto surfaceIds = SurfaceSplitter::Split(triangles, 30.0);

            REQUIRE(surfaceIds == std::vector<int>{0, 0, 1, 1});
        }

        SECTION("Surfaces are numbered by area, largest first")
        {
            auto triangles = strip(4, 0.0);
            triangles.erase(triangles.begin() + 2, triangles.begin() + 4); // Second panel

            const auto surfaceIds = SurfaceSplitter::Split(triangles, 30.0);

            REQUIRE(surfaceIds == std::vector<int>{1, 1, 0, 0, 0, 0});
        }
    }
}
