#include "HeatTransfer/Visualisation/OutlinePlotter.h"

#include <algorithm>
#include <cmath>

#include <implot3d.h>
#include <implot3d_internal.h>

#include "HeatTransfer/Visualisation/VolumeMesh.h"

namespace HeatTransfer::Visualisation
{
    void OutlinePlotter::Plot(const PartData& partData, double gridSpacing)
    {
        const auto points = BuildOutlinePoints(partData, gridSpacing);

        if (points.empty())
            return;

        ImPlot3DSpec spec;
        spec.LineColor = OUTLINE_COLOUR;
        spec.LineWeight = OUTLINE_WIDTH;
        spec.Marker = ImPlot3DMarker_None;
        spec.Stride = sizeof(Eigen::Vector3d);
        spec.Flags = ImPlot3DLineFlags_Segments | ImPlot3DLineFlags_NoLegend;

        ImPlot3D::PlotLine(
            "##Outlines", &points[0].x(), &points[0].y(), &points[0].z(), (int)points.size(), spec);
    }

    std::vector<Eigen::Vector3d> OutlinePlotter::BuildOutlinePoints(const PartData& partData,
                                                                    double gridSpacing)
    {
        const double maxLength = VolumeMesh::ComputeMaxEdge(partData.GetTriangles(), gridSpacing);

        const auto towardsCamera = GetDirectionTowardsCamera();
        const Eigen::Vector3d lift = OUTLINE_LIFT * maxLength * towardsCamera;

        std::vector<Eigen::Vector3d> points;

        for (const auto& outline : partData.GetOutlines())
        {
            if (!FacesCamera(outline, towardsCamera))
                continue;

            const Eigen::Vector3d start = outline.Start / gridSpacing + lift;
            const Eigen::Vector3d end = outline.End / gridSpacing + lift;
            const auto pieces = CutIntoPieces(start, end, maxLength);

            points.insert(points.end(), pieces.begin(), pieces.end());
        }

        return points;
    }

    Eigen::Vector3d OutlinePlotter::GetDirectionTowardsCamera()
    {
        const auto direction =
            ImPlot3D::GetCurrentPlot()->Rotation.Inverse() * ImPlot3DPoint(0.0, 0.0, 1.0);

        return Eigen::Vector3d(direction.x, direction.y, direction.z);
    }

    bool OutlinePlotter::FacesCamera(const PartOutline& outline,
                                     const Eigen::Vector3d& towardsCamera)
    {
        return outline.FirstNormal.dot(towardsCamera) > 0.0 ||
               outline.SecondNormal.dot(towardsCamera) > 0.0;
    }

    std::vector<Eigen::Vector3d> OutlinePlotter::CutIntoPieces(const Eigen::Vector3d& start,
                                                               const Eigen::Vector3d& end,
                                                               double maxLength)
    {
        const int numPieces = std::max(1, (int)std::ceil((end - start).norm() / maxLength));
        const Eigen::Vector3d step = (end - start) / numPieces;

        std::vector<Eigen::Vector3d> points;

        for (int piece = 0; piece < numPieces; piece++)
        {
            points.push_back(start + piece * step);
            points.push_back(start + (piece + 1) * step);
        }

        return points;
    }
}
