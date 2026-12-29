#pragma once

#include <filesystem>
#include <fstream>
#include <vector>

#include "HeatTransfer/Core/Tensor3d.h"

#include "HeatTransfer/IO/PointField.h"

namespace HeatTransfer::IO
{
    class VtkWriter
    {
    public:
        VtkWriter() = delete;

        static void Write(const std::filesystem::path& path,
                          double gridSpacing,
                          const std::vector<PointField>& fields);

    private:
        static void CheckFields(const std::vector<PointField>& fields);
        static void
        WriteHeader(std::ofstream& file, const std::vector<PointField>& fields, double gridSpacing);
        static void WriteField(std::ofstream& file, const PointField& field);
        static void WriteRow(std::ofstream& file,
                             const Core::Tensor3d& values,
                             Eigen::Index row,
                             Eigen::Index layer);
    };
}
