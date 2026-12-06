#include <catch2/catch_all.hpp>

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>

#include "HeatTransfer/IO/StlReader.h"

namespace HeatTransfer::Tests
{
    TEST_CASE("STL reader should read ASCII and binary files")
    {
        using HeatTransfer::IO::StlReader;

        const auto path =
            std::filesystem::temp_directory_path() / "HeatTransfer_StlReader_Test.stl";

        auto writeFile = [&](const std::string& contents)
        {
            std::ofstream file(path, std::ios::binary);
            file.write(contents.data(), (std::streamsize)contents.size());
        };

        const std::string ascii = "solid part\n"
                                  "  facet normal 0 0 1\n"
                                  "    outer loop\n"
                                  "      vertex 0 0 0\n"
                                  "      vertex 1 0 0\n"
                                  "      vertex 0 2 0\n"
                                  "    endloop\n"
                                  "  endfacet\n"
                                  "  facet normal 0 0 1\n"
                                  "    outer loop\n"
                                  "      vertex 0 0 3.5\n"
                                  "      vertex 1.0e+00 0 3.5\n"
                                  "      vertex 0 -2 3.5\n"
                                  "    endloop\n"
                                  "  endfacet\n"
                                  "endsolid part\n";

        // The same two triangles as a binary file: an 80 byte header, the triangle count, then a
        // normal, 3 vertices and a 2 byte attribute per triangle
        auto binary = [](std::string header)
        {
            header.resize(80, ' ');

            const std::uint32_t numTriangles = 2;
            const float triangles[2][12] = {{0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 2, 0},
                                            {0, 0, 1, 0, 0, 3.5f, 1, 0, 3.5f, 0, -2, 3.5f}};

            std::string contents = header;
            contents.append((const char*)&numTriangles, sizeof(numTriangles));

            for (const auto& triangle : triangles)
            {
                contents.append((const char*)triangle, sizeof(triangle));
                contents.append(2, '\0');
            }

            return contents;
        };

        auto requireTwoTriangles = [](const std::vector<HeatTransfer::Core::Triangle>& triangles)
        {
            REQUIRE(triangles.size() == 2);

            REQUIRE(triangles[0].Vertices[1] == Eigen::Vector3d(1.0, 0.0, 0.0));
            REQUIRE(triangles[0].Vertices[2] == Eigen::Vector3d(0.0, 2.0, 0.0));
            REQUIRE(triangles[1].Vertices[1] == Eigen::Vector3d(1.0, 0.0, 3.5));
            REQUIRE(triangles[1].Vertices[2] == Eigen::Vector3d(0.0, -2.0, 3.5));
        };

        SECTION("ASCII file gives one triangle per facet")
        {
            writeFile(ascii);

            requireTwoTriangles(StlReader::Read(path));
        }

        SECTION("Binary file gives one triangle per facet")
        {
            writeFile(binary("binary part"));

            requireTwoTriangles(StlReader::Read(path));
        }

        SECTION("Binary file is read as binary even if its header starts with solid")
        {
            writeFile(binary("solid part"));

            requireTwoTriangles(StlReader::Read(path));
        }

        SECTION("Incomplete ASCII triangle is an error")
        {
            writeFile("solid part\n vertex 0 0 0\n vertex 1 0 0\nendsolid part\n");

            REQUIRE_THROWS_AS(StlReader::Read(path), std::runtime_error);
        }

        SECTION("Truncated binary file is an error")
        {
            const auto contents = binary("binary part");
            writeFile(contents.substr(0, contents.size() - 10));

            REQUIRE_THROWS_AS(StlReader::Read(path), std::runtime_error);
        }

        SECTION("Missing file is an error")
        {
            std::filesystem::remove(path);

            REQUIRE_THROWS_AS(StlReader::Read(path), std::runtime_error);
        }

        std::filesystem::remove(path);
    }
}
