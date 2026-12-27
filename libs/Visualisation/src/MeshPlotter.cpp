#include "HeatTransfer/Visualisation/MeshPlotter.h"

#include <implot3d.h>

namespace HeatTransfer::Visualisation
{
    void MeshPlotter::Plot(const char* label, VolumeMesh& mesh)
    {
        if (mesh.IsEmpty())
            return;

        ImPlot3DSpec spec;
        spec.FillAlpha = 1.0f;
        spec.FillColors = mesh.GetColours().data();
        spec.Marker = ImPlot3DMarker_None;
        spec.Flags = ImPlot3DMeshFlags_NoLegend | ImPlot3DMeshFlags_NoLines;

        ImPlot3D::PlotMesh(label,
                           mesh.GetXs().data(),
                           mesh.GetYs().data(),
                           mesh.GetZs().data(),
                           mesh.GetIndices().data(),
                           (int)mesh.GetXs().size(),
                           (int)mesh.GetIndices().size(),
                           spec);
    }
}
