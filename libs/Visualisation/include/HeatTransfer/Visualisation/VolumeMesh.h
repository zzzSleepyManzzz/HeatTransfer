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
        void AddSurface(const SliceData& slice, double valueMin, double valueMax, int colormap);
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

        void AddGrid(const SliceData& slice,
                     const std::vector<double>& xs,
                     const std::vector<double>& ys,
                     const std::vector<double>& zs,
                     double valueMin,
                     double valueMax,
                     int colormap);

        void AddTriangles(const std::vector<Core::Triangle>& partGeometry,
                          double gridSpacing,
                          const Eigen::Vector3d& gridMax,
                          const std::function<ImU32(std::size_t triangle,
                                                    const Eigen::Vector3d& point)>& getColour);

        static double ComputeSignedVolume(const std::vector<Core::Triangle>& partGeometry);
        static int CountSegments(const Eigen::Vector3d& a,
                                 const Eigen::Vector3d& b,
                                 const Eigen::Vector3d& c,
                                 double maxEdge);
        static double SampleField(const Core::Tensor3d& field,
                                  const Core::Tensor3d& pointMask,
                                  const Eigen::Vector3d& point);
    };
}
