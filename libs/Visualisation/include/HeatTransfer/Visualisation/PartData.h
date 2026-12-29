#pragma once

#include <map>
#include <optional>
#include <string>
#include <vector>

#include "HeatTransfer/Core/Triangle.h"

#include "HeatTransfer/SimulationRunner/SurfaceSplitter.h"

#include "HeatTransfer/Visualisation/PartOutline.h"
#include "HeatTransfer/Visualisation/PartSurface.h"

namespace HeatTransfer::Visualisation
{
    class PartData
    {
    public:
        PartData(const std::vector<Core::Triangle>& partGeometry, double splitAngleDegrees);

        std::optional<int> FindClosestSurface(const Eigen::Vector3d& rayOrigin,
                                              const Eigen::Vector3d& rayDirection) const;

        const std::vector<Core::Triangle>& GetTriangles() const;
        const std::vector<int>& GetSurfaceIds() const;
        const std::vector<PartSurface>& GetSurfaces() const;
        const std::vector<PartOutline>& GetOutlines() const;

    private:
        using Edge = SimulationRunner::SurfaceSplitter::Edge;

        static constexpr double ALIGNMENT_THRESHOLD = 0.999;

        std::vector<Core::Triangle> _triangles;
        std::vector<int> _surfaceIds;
        std::vector<PartSurface> _surfaces;
        std::vector<PartOutline> _outlines;

        void BuildPart(const std::vector<Core::Triangle>& partGeometry, double splitAngleDegrees);
        std::vector<Eigen::Vector3d> ComputeSurfaceAreaVectors(int numSurfaces) const;
        void BuildSurfaces(const std::vector<double>& areas,
                           const std::vector<Eigen::Vector3d>& areaVectors);
        void BuildOutlines();
        std::map<Edge, std::vector<int>> FindTrianglesOnEdges() const;
        void AddOutline(const Edge& edge, int firstTriangle, int secondTriangle);

        static Eigen::Vector3d ComputeAreaVector(const Core::Triangle& triangle);
        static std::string DescribeDirection(const Eigen::Vector3d& areaVector, double area);

        static std::optional<double> ComputeHitDistance(const Core::Triangle& triangle,
                                                        const Eigen::Vector3d& rayOrigin,
                                                        const Eigen::Vector3d& rayDirection);
    };
}
