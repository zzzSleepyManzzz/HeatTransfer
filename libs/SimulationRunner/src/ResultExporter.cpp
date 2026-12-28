#include "HeatTransfer/SimulationRunner/ResultExporter.h"

#include <tracy/Tracy.hpp>

#include "HeatTransfer/IO/VtkWriter.h"

namespace HeatTransfer::SimulationRunner
{
    void ResultExporter::Export(const std::filesystem::path& path,
                                const SimulationConfig& config,
                                const SimulationOutput& output)
    {
        ZoneScoped;

        IO::VtkWriter::Write(path,
                             config.Parameters.GridSpacing,
                             {{"Temperature", output.TemperatureTensor},
                              {"Residual", output.ResidualTensor},
                              {"PointMask", output.PointMask}});
    }
}
