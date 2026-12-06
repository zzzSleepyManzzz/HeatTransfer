#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <vector>

#include "HeatTransfer/Core/Triangle.h"

namespace HeatTransfer::IO
{
    class StlReader
    {
    public:
        StlReader() = delete;

        // Reads the triangles of an ASCII or binary STL file, in the units of the file
        static std::vector<Core::Triangle> Read(const std::filesystem::path& path);

    private:
        static constexpr std::size_t HEADER_SIZE = 80;
        static constexpr std::size_t COUNT_SIZE = 4;
        static constexpr std::size_t NORMAL_SIZE = 12; // 3 floats
        static constexpr std::size_t ATTRIBUTE_SIZE = 2;
        static constexpr std::size_t TRIANGLE_SIZE = 50; // Normal, 3 vertices and attribute

        static bool IsBinary(std::ifstream& file, std::uintmax_t fileSize);
        static std::uint32_t ReadTriangleCount(std::ifstream& file);

        static std::vector<Core::Triangle> ReadBinary(std::ifstream& file);
        static Eigen::Vector3d ReadVertex(std::ifstream& file);

        static std::vector<Core::Triangle> ReadAscii(std::ifstream& file);
    };
}
