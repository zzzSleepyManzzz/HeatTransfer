#include "HeatTransfer/IO/VtkWriter.h"

#include <format>
#include <iterator>
#include <stdexcept>
#include <string>

#include <tracy/Tracy.hpp>

namespace HeatTransfer::IO
{
    void VtkWriter::Write(const std::filesystem::path& path,
                          double gridSpacing,
                          const std::vector<PointField>& fields)
    {
        ZoneScoped;

        CheckFields(fields);

        std::ofstream file(path);

        if (!file)
            throw std::runtime_error(std::format("Could not create VTK file: {}", path.string()));

        WriteHeader(file, fields, gridSpacing);

        for (const auto& field : fields)
        {
            WriteField(file, field);
        }

        file.close();

        if (!file)
            throw std::runtime_error(std::format("Could not write VTK file: {}", path.string()));
    }

    void VtkWriter::CheckFields(const std::vector<PointField>& fields)
    {
        if (fields.empty())
            throw std::invalid_argument("VTK file needs at least one field");

        for (const auto& field : fields)
        {
            if (field.Name.empty() || field.Name.contains(' '))
                throw std::invalid_argument("VTK field names can't be empty or have spaces");

            if (field.Values->dimensions() != fields[0].Values->dimensions())
                throw std::invalid_argument("VTK fields must all be the same size");
        }
    }

    void VtkWriter::WriteHeader(std::ofstream& file,
                                const std::vector<PointField>& fields,
                                double gridSpacing)
    {
        // Format is:
        //
        // # vtk DataFile Version 3.0
        // HeatTransfer result
        // ASCII
        // DATASET STRUCTURED_POINTS
        // DIMENSIONS <columns> <rows> <layers>
        // ORIGIN 0 0 0
        // SPACING <gridSpacing> <gridSpacing> <gridSpacing>
        // POINT_DATA <rows * columns * layers>
        // FIELD FieldData <number of fields>

        const auto& values = *fields[0].Values;

        const auto rows = values.dimension(0);
        const auto columns = values.dimension(1);
        const auto layers = values.dimension(2);

        file << "# vtk DataFile Version 3.0\n";
        file << "HeatTransfer result\n";
        file << "ASCII\n";
        file << "DATASET STRUCTURED_POINTS\n";
        file << std::format("DIMENSIONS {} {} {}\n", columns, rows, layers);
        file << "ORIGIN 0 0 0\n";
        file << std::format("SPACING {} {} {}\n", gridSpacing, gridSpacing, gridSpacing);
        file << std::format("POINT_DATA {}\n", values.size());
        file << std::format("FIELD FieldData {}\n", fields.size());
    }

    void VtkWriter::WriteField(std::ofstream& file, const PointField& field)
    {
        // Format is:
        //
        // <field name> 1 <number of values> double
        // <value 1> <value 2> ... <value n>
        // etc.

        const auto& values = *field.Values;

        file << std::format("{} 1 {} double\n", field.Name, values.size());

        for (Eigen::Index layer = 0; layer < values.dimension(2); layer++)
        {
            for (Eigen::Index row = 0; row < values.dimension(0); row++)
            {
                WriteRow(file, values, row, layer);
            }
        }
    }

    void VtkWriter::WriteRow(std::ofstream& file,
                             const Core::Tensor3d& values,
                             Eigen::Index row,
                             Eigen::Index layer)
    {
        std::string line;

        for (Eigen::Index column = 0; column < values.dimension(1); column++)
        {
            if (column > 0)
                line += ' ';

            double value = values(row, column, layer);
            std::format_to(std::back_inserter(line), "{}", value);
        }

        line += '\n';
        file << line;
    }
}
