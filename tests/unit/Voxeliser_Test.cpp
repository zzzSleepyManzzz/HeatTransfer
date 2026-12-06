#include <catch2/catch_all.hpp>

#include <stdexcept>
#include <utility>
#include <vector>

#include "HeatTransfer/Core/SimulationParameters.h"
#include "HeatTransfer/Core/Tensor3dMapper.h"
#include "HeatTransfer/Core/Triangle.h"

#include "HeatTransfer/Solver/Discretisation/Voxeliser.h"

namespace HeatTransfer::Tests
{
    TEST_CASE("Voxeliser should mark the cells inside the triangles")
    {
        using HeatTransfer::Core::Tensor3dMapper;
        using HeatTransfer::Core::Triangle;
        using HeatTransfer::Solver::Voxeliser;

        HeatTransfer::Core::SimulationParameters parameters = {
            .Rows = 10, .Columns = 11, .Layers = 12, .GridSpacing = 0.01};

        auto box = [](const Eigen::Vector3d& min, const Eigen::Vector3d& max)
        {
            const double x0 = min.x(), y0 = min.y(), z0 = min.z();
            const double x1 = max.x(), y1 = max.y(), z1 = max.z();

            std::vector<Triangle> triangles;

            // Anticlockwise, seen from outside
            auto face = [&](const Eigen::Vector3d& a,
                            const Eigen::Vector3d& b,
                            const Eigen::Vector3d& c,
                            const Eigen::Vector3d& d)
            {
                triangles.push_back({{a, b, c}});
                triangles.push_back({{a, c, d}});
            };

            face({x0, y0, z0}, {x0, y1, z0}, {x1, y1, z0}, {x1, y0, z0});
            face({x0, y0, z1}, {x1, y0, z1}, {x1, y1, z1}, {x0, y1, z1});
            face({x0, y0, z0}, {x1, y0, z0}, {x1, y0, z1}, {x0, y0, z1});
            face({x0, y1, z0}, {x0, y1, z1}, {x1, y1, z1}, {x1, y1, z0});
            face({x0, y0, z0}, {x0, y0, z1}, {x0, y1, z1}, {x0, y1, z0});
            face({x1, y0, z0}, {x1, y1, z0}, {x1, y1, z1}, {x1, y0, z1});

            return triangles;
        };

        auto flip = [](std::vector<Triangle> triangles)
        {
            for (auto& triangle : triangles)
            {
                std::swap(triangle.Vertices[1], triangle.Vertices[2]);
            }

            return triangles;
        };

        // Columns 2 to 8, rows 3 to 7 and layers 4 to 6
        const auto boxTriangles =
            box(Eigen::Vector3d(0.02, 0.03, 0.04), Eigen::Vector3d(0.09, 0.08, 0.07));

        auto requireBoxCells = [](const HeatTransfer::Core::Tensor3d& solidMask)
        {
            REQUIRE(solidMask(3, 2, 4) == 1.0); // First cell
            REQUIRE(solidMask(7, 8, 6) == 1.0); // Last cell
            REQUIRE(Tensor3dMapper::AsVector(solidMask).sum() == 5 * 7 * 3);
        };

        SECTION("Mask has one cell fewer than grid points along each axis")
        {
            const auto solidMask = Voxeliser::BuildSolidMask(boxTriangles, parameters);

            REQUIRE(solidMask.dimension(0) == 9);
            REQUIRE(solidMask.dimension(1) == 10);
            REQUIRE(solidMask.dimension(2) == 11);
        }

        SECTION("Box gives the cells inside it")
        {
            requireBoxCells(Voxeliser::BuildSolidMask(boxTriangles, parameters));
        }

        SECTION("Box facing inwards gives the same cells")
        {
            requireBoxCells(Voxeliser::BuildSolidMask(flip(boxTriangles), parameters));
        }

        SECTION("Hollow box is empty inside its cavity")
        {
            // Cells 1 to 8 are in the outer box and 4 to 6 in the cavity
            auto triangles =
                box(Eigen::Vector3d(0.01, 0.01, 0.01), Eigen::Vector3d(0.09, 0.09, 0.09));
            const auto cavity =
                flip(box(Eigen::Vector3d(0.04, 0.04, 0.04), Eigen::Vector3d(0.07, 0.07, 0.07)));

            triangles.insert(triangles.end(), cavity.begin(), cavity.end());

            const auto solidMask = Voxeliser::BuildSolidMask(triangles, parameters);

            REQUIRE(solidMask(5, 5, 5) == 0.0); // Cavity
            REQUIRE(solidMask(2, 2, 2) == 1.0); // Wall
            REQUIRE(solidMask(0, 0, 0) == 0.0); // Outside
            REQUIRE(Tensor3dMapper::AsVector(solidMask).sum() == 8 * 8 * 8 - 3 * 3 * 3);
        }

        SECTION("No triangles is an error")
        {
            REQUIRE_THROWS_AS(Voxeliser::BuildSolidMask({}, parameters), std::invalid_argument);
        }
    }
}
