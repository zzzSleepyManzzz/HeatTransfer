#pragma once

#include "HeatTransfer/Visualisation/VolumeMesh.h"

namespace HeatTransfer::Visualisation
{
    class MeshPlotter
    {
    public:
        MeshPlotter() = delete;

        static void Plot(const char* label, VolumeMesh& mesh);
    };
}
