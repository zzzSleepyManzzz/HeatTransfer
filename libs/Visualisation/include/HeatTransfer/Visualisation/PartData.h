#pragma once

#include <map>
#include <optional>
#include <string>
#include <vector>

#include "HeatTransfer/Core/SimulationParameters.h"
#include "HeatTransfer/Core/Triangle.h"

#include "HeatTransfer/SimulationRunner/SimulationConfig.h"
#include "HeatTransfer/SimulationRunner/SurfaceSplitter.h"

#include "HeatTransfer/Visualisation/PartOutline.h"
#include "HeatTransfer/Visualisation/PartSurface.h"

namespace HeatTransfer::Visualisation
{
    class PartData
    {
    public:
        PartData(const SimulationRunner::SimulationConfig& config, double splitAngleDegrees);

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

        void BuildBox(const Core::SimulationParameters& parameters);
        void AddBoxFace(const char* name,
                        const Eigen::Vector3d& start,
                        const Eigen::Vector3d& firstSide,
                        const Eigen::Vector3d& secondSide);
        void BuildPart(const std::vector<Core::Triangle>& partGeometry, double splitAngleDegrees);
        std::vector<double> ComputeSurfaceAreas(int numSurfaces) const;
        std::vector<Eigen::Vector3d> ComputeSurfaceAreaVectors(int numSurfaces) const;
        void BuildSurfaces(const std::vector<int>& surfacesByAreaDescending,
                           const std::vector<double>& areas,
                           const std::vector<Eigen::Vector3d>& areaVectors);
        void RenumberSurfaceIds(const std::vector<int>& surfacesByAreaDescending);
        void BuildOutlines();
        std::map<Edge, std::vector<int>> FindTrianglesOnEdges() const;
        void AddOutline(const Edge& edge, int firstTriangle, int secondTriangle);

        static Eigen::Vector3d ComputeAreaVector(const Core::Triangle& triangle);
        static std::vector<int> SortSurfacesByAreaDescending(const std::vector<double>& areas);
        static std::string DescribeDirection(const Eigen::Vector3d& areaVector, double area);

        static std::optional<double> ComputeHitDistance(const Core::Triangle& triangle,
                                                        const Eigen::Vector3d& rayOrigin,
                                                        const Eigen::Vector3d& rayDirection);
    };
}
