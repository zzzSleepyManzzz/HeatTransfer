#include "HeatTransfer/IO/StlReader.h"

#include <array>
#include <bit>
#include <format>
#include <stdexcept>
#include <string>

#include <tracy/Tracy.hpp>

namespace HeatTransfer::IO
{
    std::vector<Core::Triangle> StlReader::Read(const std::filesystem::path& path)
    {
        ZoneScoped;

        std::ifstream file(path, std::ios::binary);

        if (!file)
            throw std::runtime_error(std::format("Could not open STL file: {}", path.string()));

        const auto fileSize = std::filesystem::file_size(path);

        auto triangles = IsBinary(file, fileSize) ? ReadBinary(file) : ReadAscii(file);

        if (triangles.empty())
            throw std::runtime_error(std::format("STL file has no triangles: {}", path.string()));

        return triangles;
    }

    bool StlReader::IsBinary(std::ifstream& file, std::uintmax_t fileSize)
    {
        // A binary file consists of a header, a triangle count and triangles
        // Can determine if binary via size check

        // Header: 80 bytes
        // Triangle count: 4 bytes
        // Each triangle: 50 bytes

        // Each triangle consists of:
        //  - 12 byte normal (3 floats)
        //  - 36 byte vertices (3 vertices, 3 floats each)
        //  - 2 byte attribute

        if (fileSize < HEADER_SIZE + COUNT_SIZE)
            return false;

        const std::uintmax_t numTriangles = ReadTriangleCount(file);

        return fileSize == HEADER_SIZE + COUNT_SIZE + numTriangles * TRIANGLE_SIZE;
    }

    std::uint32_t StlReader::ReadTriangleCount(std::ifstream& file)
    {
        // Triangle count is straight after the header

        file.seekg(HEADER_SIZE);

        std::uint32_t numTriangles = 0;
        file.read((char*)&numTriangles, sizeof(numTriangles));

        return numTriangles;
    }

    std::vector<Core::Triangle> StlReader::ReadBinary(std::ifstream& file)
    {
        // Binary STL values are little-endian, and are read straight into memory
        static_assert(std::endian::native == std::endian::little);

        const std::uint32_t numTriangles = ReadTriangleCount(file);

        std::vector<Core::Triangle> triangles;
        triangles.reserve(numTriangles);

        for (std::uint32_t i = 0; i < numTriangles; i++)
        {
            // Each triangle consists of:
            //  - 12 byte normal (3 floats)
            //  - 36 byte vertices (3 vertices, 3 floats each)
            //  - 2 byte attribute

            file.ignore(NORMAL_SIZE);

            Core::Triangle triangle;

            for (auto& vertex : triangle.Vertices)
            {
                vertex = ReadVertex(file);
            }

            file.ignore(ATTRIBUTE_SIZE);

            triangles.push_back(triangle);
        }

        return triangles;
    }

    Eigen::Vector3d StlReader::ReadVertex(std::ifstream& file)
    {
        // Each vertex is 3 floats (12 bytes)

        std::array<float, 3> vertex = {};
        file.read((char*)vertex.data(), sizeof(vertex));

        return Eigen::Vector3d(vertex[0], vertex[1], vertex[2]);
    }

    std::vector<Core::Triangle> StlReader::ReadAscii(std::ifstream& file)
    {
        // An ASCII file is words and numbers. Each >> reads the next one, skipping spaces and
        // newlines, so lines and indentation don't matter:
        //
        //     solid name
        //       facet normal 0 0 1
        //         outer loop
        //           vertex 0 0 0
        //           vertex 1 0 0
        //           vertex 0 1 0
        //         endloop
        //       endfacet
        //     endsolid name
        //

        // Start from the beginning, as IsBinary may have read ahead
        file.seekg(0);

        std::string word;
        file >> word;

        if (word != "solid")
            throw std::runtime_error("File is not a valid STL file");

        std::vector<Core::Triangle> triangles;

        while (file >> word)
        {
            if (word != "vertex")
                continue;

            Core::Triangle triangle;

            for (std::size_t v = 0; v < 3; v++)
            {
                // The 3 vertices of a triangle are on consecutive lines
                if (v > 0 && !(file >> word && word == "vertex"))
                    throw std::runtime_error("STL file has an incomplete triangle");

                auto& vertex = triangle.Vertices[v];

                if (!(file >> vertex.x() >> vertex.y() >> vertex.z()))
                    throw std::runtime_error("STL file has an invalid vertex");
            }

            triangles.push_back(triangle);
        }

        return triangles;
    }
}
