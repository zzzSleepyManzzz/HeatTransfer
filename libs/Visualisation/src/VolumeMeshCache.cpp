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

        std::array<int, 3> planeIndex;

        for (int axis = 0; axis < 3; axis++)
            planeIndex[axis] =
                Slicer::ClampIndex(fieldValues, (SliceAxis)axis, state.PlaneIndex[axis]);

        const bool upToDate = _source == data && _timeStep == data->GetTimeStep() &&
                              _field == field && _showPlane == state.ShowPlane &&
                              _planeIndex == planeIndex && _showSurface == state.ShowSurface &&
                              _colorMap == colormap;

        if (upToDate)
            return;

        ZoneScoped;

        const double tMin = data->GetFieldMin(field);
        const double tMax = data->GetFieldMax(field);

        auto slice = [&](SliceAxis axis, int index, int targetNumPoints)
        { return Slicer::Slice(fieldValues, data->GetPointMask(), axis, index, targetNumPoints); };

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

                _sliceMesh.AddSlice(slice((SliceAxis)axis, planeIndex[axis], targetNumPoints),
                                    tMin,
                                    tMax,
                                    colormap);
            }
        }

        _partMesh.Clear();

        if (state.ShowSurface)
        {
            _partMesh.AddPart(config->PartGeometry,
                              config->Parameters.GridSpacing,
                              fieldValues,
                              data->GetPointMask(),
                              tMin,
                              tMax,
                              colormap);
        }

        _source = data;
        _timeStep = data->GetTimeStep();
        _field = field;
        _showPlane = state.ShowPlane;
        _planeIndex = planeIndex;
        _showSurface = state.ShowSurface;
        _colorMap = colormap;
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
