#include <catch2/catch_all.hpp>

#include <filesystem>
#include <fstream>
#include <memory>
#include <sstream>
#include <stdexcept>

#include "HeatTransfer/IO/VtkWriter.h"

namespace HeatTransfer::Tests
{
    TEST_CASE("VTK writer should write fields on the grid points")
    {
        using HeatTransfer::Core::Tensor3d;
        using HeatTransfer::IO::VtkWriter;

        const auto path =
            std::filesystem::temp_directory_path() / "HeatTransfer_VtkWriter_Test.vtk";

        auto temperature = std::make_shared<Tensor3d>(2, 3, 2);
        temperature->setValues(
            {{{0, 1}, {10, 11}, {20, 21}}, {{100, 101}, {110, 111}, {120, 121}}});

        SECTION("File has the grid, then the values with x changing fastest")
        {
            VtkWriter::Write(path, 0.5, {{"Temperature", temperature}});

            std::stringstream contents;
            contents << std::ifstream(path).rdbuf();

            REQUIRE(contents.str() == "# vtk DataFile Version 3.0\n"
                                      "HeatTransfer result\n"
                                      "ASCII\n"
                                      "DATASET STRUCTURED_POINTS\n"
                                      "DIMENSIONS 3 2 2\n"
                                      "ORIGIN 0 0 0\n"
                                      "SPACING 0.5 0.5 0.5\n"
                                      "POINT_DATA 12\n"
                                      "FIELD FieldData 1\n"
                                      "Temperature 1 12 double\n"
                                      "0 10 20\n"
                                      "100 110 120\n"
                                      "1 11 21\n"
                                      "101 111 121\n");
        }

        SECTION("Invalid fields are an error")
        {
            const auto smallField = std::make_shared<Tensor3d>(1, 1, 1);

            REQUIRE_THROWS_AS(VtkWriter::Write(path, 0.5, {}), std::invalid_argument);
            REQUIRE_THROWS_AS(VtkWriter::Write(path, 0.5, {{"Bad name", temperature}}),
                              std::invalid_argument);
            REQUIRE_THROWS_AS(
                VtkWriter::Write(path, 0.5, {{"Temperature", temperature}, {"Small", smallField}}),
                std::invalid_argument);
        }

        std::filesystem::remove(path);
    }
}
