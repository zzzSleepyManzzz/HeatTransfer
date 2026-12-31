#include <catch2/catch_all.hpp>

#include <vector>

#include "HeatTransfer/Core/Triangle.h"

#include "HeatTransfer/SimulationRunner/MeshDecimator.h"

namespace HeatTransfer::Tests
{
    TEST_CASE("Mesh decimator should reduce large parts to the maximum triangle count")
    {
        using HeatTransfer::Core::Triangle;
        using HeatTransfer::SimulationRunner::MeshDecimator;

        auto cube = [](int numSquaresPerSide)
        {
            const double side = numSquaresPerSide;
            const Eigen::Vector3d origin = Eigen::Vector3d::Zero();
            const Eigen::Vector3d x = Eigen::Vector3d::UnitX();
            const Eigen::Vector3d y = Eigen::Vector3d::UnitY();
            const Eigen::Vector3d z = Eigen::Vector3d::UnitZ();

            std::vector<Triangle> triangles;

            auto addFace = [&](const Eigen::Vector3d& start,
                               const Eigen::Vector3d& u,
                               const Eigen::Vector3d& v)
            {
                for (int i = 0; i < numSquaresPerSide; i++)
                {
                    for (int j = 0; j < numSquaresPerSide; j++)
                    {
                        const Eigen::Vector3d corner = start + (double)i * u + (double)j * v;

                        triangles.push_back({{corner, corner + u, corner + u + v}});
                        triangles.push_back({{corner, corner + u + v, corner + v}});
                    }
                }
            };

            addFace(origin, z, y);
            addFace(side * x, y, z);
            addFace(origin, x, z);
            addFace(side * y, z, x);
            addFace(origin, y, x);
            addFace(side * z, x, y);

            return triangles;
        };

        auto volume = [](const std::vector<Triangle>& triangles)
        {
            double total = 0.0;

            for (const auto& triangle : triangles)
            {
                const auto& [a, b, c] = triangle.Vertices;
                total += a.dot(b.cross(c)) / 6.0;
            }

            return total;
        };

        SECTION("Parts at or below the limit are unchanged")
        {
            const auto triangles = cube(10);

            REQUIRE(MeshDecimator::Decimate(triangles) == triangles);
        }

        SECTION("Larger parts are reduced to the limit and keep their shape")
        {
            const auto triangles = cube(70);
            const auto decimated = MeshDecimator::Decimate(triangles);

            REQUIRE((int)triangles.size() > MeshDecimator::MAX_TRIANGLES);
            REQUIRE((int)decimated.size() <= MeshDecimator::MAX_TRIANGLES);
            REQUIRE(volume(decimated) == Catch::Approx(volume(triangles)));
        }
    }
}
