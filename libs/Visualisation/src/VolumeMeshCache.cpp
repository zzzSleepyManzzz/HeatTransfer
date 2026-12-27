#include "HeatTransfer/Visualisation/VolumeMeshCache.h"

#include <tracy/Tracy.hpp>

#include "HeatTransfer/Visualisation/Slicer.h"

namespace HeatTransfer::Visualisation
{
    void VolumeMeshCache::Update(std::shared_ptr<RenderFrameData> data,
                                 std::shared_ptr<const SimulationRunner::SimulationConfig> config,
                                 PlotField field,
                                 const VolumeViewState& state)
    {
        // Slices up to 3 planes, downsamples them, and builds coloured meshes
        // When the surface is shown, the part's triangles are coloured instead of the planes
        // Only rebuilds on a new result or a change to the time step, colour map, planes or surface

        const auto& fieldValues = data->GetField(field);
        const int colormap =
            field == PlotField::RESIDUAL ? state.ResidualColorMap : state.TemperatureColorMap;

        const auto planeIndex = ClampPlaneIndices(fieldValues, state);

        if (IsUpToDate(data, field, state, planeIndex, colormap))
            return;

        ZoneScoped;

        BuildSliceMesh(data, field, state, planeIndex, colormap);
        BuildPartMesh(data, config, field, state, colormap);

        _source = data;
        _timeStep = data->GetTimeStep();
        _field = field;
        _showPlane = state.ShowPlane;
        _planeIndex = planeIndex;
        _showSurface = state.ShowSurface;
        _colorMap = colormap;
    }

    std::array<int, 3> VolumeMeshCache::ClampPlaneIndices(const Core::Tensor3d& fieldValues,
                                                          const VolumeViewState& state)
    {
        std::array<int, 3> planeIndex;

        for (int axis = 0; axis < 3; axis++)
            planeIndex[axis] =
                Slicer::ClampIndex(fieldValues, (SliceAxis)axis, state.PlaneIndex[axis]);

        return planeIndex;
    }

    bool VolumeMeshCache::IsUpToDate(std::shared_ptr<RenderFrameData> data,
                                     PlotField field,
                                     const VolumeViewState& state,
                                     const std::array<int, 3>& planeIndex,
                                     int colormap) const
    {
        return _source == data && _timeStep == data->GetTimeStep() && _field == field &&
               _showPlane == state.ShowPlane && _planeIndex == planeIndex &&
               _showSurface == state.ShowSurface && _colorMap == colormap;
    }

    void VolumeMeshCache::BuildSliceMesh(std::shared_ptr<RenderFrameData> data,
                                         PlotField field,
                                         const VolumeViewState& state,
                                         const std::array<int, 3>& planeIndex,
                                         int colormap)
    {
        const auto& fieldValues = data->GetField(field);

        const double tMin = data->GetFieldMin(field);
        const double tMax = data->GetFieldMax(field);

        const int xSize = Slicer::AxisSize(fieldValues, SliceAxis::X);
        const int ySize = Slicer::AxisSize(fieldValues, SliceAxis::Y);
        const int zSize = Slicer::AxisSize(fieldValues, SliceAxis::Z);

        const std::array<int, 3> numPlanePoints = {ySize * zSize, xSize * zSize, xSize * ySize};

        int numShownPoints = 0;

        for (int axis = 0; axis < 3; axis++)
        {
            if (state.ShowPlane[axis])
            {
                numShownPoints += numPlanePoints[axis];
            }
        }

        _sliceMesh.Clear();

        for (int axis = 0; axis < 3; axis++)
        {
            if (state.ShowPlane[axis] && !state.ShowSurface)
            {
                const int targetNumPoints =
                    (int)((double)PLANE_POINTS * numPlanePoints[axis] / numShownPoints);

                const auto slice = Slicer::Slice(fieldValues,
                                                 data->GetPointMask(),
                                                 (SliceAxis)axis,
                                                 planeIndex[axis],
                                                 targetNumPoints);

                _sliceMesh.AddSlice(slice, tMin, tMax, colormap);
            }
        }
    }

    void
    VolumeMeshCache::BuildPartMesh(std::shared_ptr<RenderFrameData> data,
                                   std::shared_ptr<const SimulationRunner::SimulationConfig> config,
                                   PlotField field,
                                   const VolumeViewState& state,
                                   int colormap)
    {
        _partMesh.Clear();

        if (state.ShowSurface)
        {
            _partMesh.AddPart(config->PartGeometry,
                              config->Parameters.GridSpacing,
                              data->GetField(field),
                              data->GetPointMask(),
                              data->GetFieldMin(field),
                              data->GetFieldMax(field),
                              colormap);
        }
    }

    VolumeMesh& VolumeMeshCache::GetPartMesh()
    {
        return _partMesh;
    }

    VolumeMesh& VolumeMeshCache::GetSliceMesh()
    {
        return _sliceMesh;
    }
}
