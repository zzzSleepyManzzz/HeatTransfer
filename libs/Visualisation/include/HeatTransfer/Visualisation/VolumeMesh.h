#pragma once

#include <functional>
#include <vector>

#include <imgui.h>
#include <implot3d.h>

#include "HeatTransfer/Core/SimulationParameters.h"
#include "HeatTransfer/Core/Tensor3d.h"
#include "HeatTransfer/Core/Triangle.h"

#include "HeatTransfer/Visualisation/SliceData.h"

namespace HeatTransfer::Visualisation
{
    class VolumeMesh
    {
    public:
        void AddSlice(const SliceData& slice, double valueMin, double valueMax, int colormap);
        void AddPart(const std::vector<Core::Triangle>& partGeometry,
                     double gridSpacing,
                     const Core::Tensor3d& field,
                     const Core::Tensor3d& pointMask,
                     double valueMin,
                     double valueMax,
                     int colormap);
        void AddPartSurfaces(const std::vector<Core::Triangle>& partGeometry,
                             const Core::SimulationParameters& parameters,
                             const std::vector<ImU32>& triangleColours);

        VolumeMesh BuildFrontFaces(const ImPlot3DQuat& rotation) const;

        void Clear();
        bool IsEmpty() const;

        static double ComputeMaxEdge(const std::vector<Core::Triangle>& partGeometry,
                                     double gridSpacing);

        const std::vector<double>& GetXs() const;
        const std::vector<double>& GetYs() const;
        const std::vector<double>& GetZs() const;
        const std::vector<unsigned int>& GetIndices() const;
        std::vector<ImU32>& GetColours();

    private:
        static constexpr double MAX_EDGE = 3.0;
        static constexpr int TARGET_TRIANGLES = 30000;

        std::vector<double> _xs;
        std::vector<double> _ys;
        std::vector<double> _zs;
        std::vector<unsigned int> _indices;
        std::vector<ImU32> _colours; // One per index, since ImPlot3D colours triangle corners

        using ColourFunction =
            std::function<ImU32(std::size_t triangle, const Eigen::Vector3d& point)>;

        static std::vector<ImU32> MapToColours(const std::vector<double>& values,
                                               double valueMin,
                                               double valueMax,
                                               int colormap);
        static ImU32 MapToColour(double value, double valueMin, double valueMax, int colormap);
        void AddSliceCell(const SliceData& slice,
                          const std::vector<ImU32>& vertexColours,
                          unsigned int base,
                          int u,
                          int v);

        void AddTriangles(const std::vector<Core::Triangle>& partGeometry,
                          double gridSpacing,
                          const Eigen::Vector3d& gridMax,
                          const ColourFunction& getColour);

        static double ComputeSignedVolume(const std::vector<Core::Triangle>& partGeometry);
        void AddSubdividedTriangle(const Eigen::Vector3d& a,
                                   const Eigen::Vector3d& b,
                                   const Eigen::Vector3d& c,
                                   double maxEdge,
                                   std::size_t triangle,
                                   const ColourFunction& getColour);
        static int CountSegments(const Eigen::Vector3d& a,
                                 const Eigen::Vector3d& b,
                                 const Eigen::Vector3d& c,
                                 double maxEdge);
        void AddCorner(double x, double y, double z, ImU32 colour);
        static double SampleField(const Core::Tensor3d& field,
                                  const Core::Tensor3d& pointMask,
                                  const Eigen::Vector3d& point);

        ImPlot3DPoint GetCornerPosition(std::size_t corner) const;
        static ImU32 ShadeColour(ImU32 colour, float shade);
    };
}
