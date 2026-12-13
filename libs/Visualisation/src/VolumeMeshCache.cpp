#include "HeatTransfer/Visualisation/VolumeMeshCache.h"

#include <utility>

#include <tracy/Tracy.hpp>

#include "HeatTransfer/Visualisation/Slicer.h"

namespace HeatTransfer::Visualisation
{
    void VolumeMeshCache::Update(std::shared_ptr<RenderFrameData> data,
                                 std::shared_ptr<const SimulationRunner::SimulationConfig> config,
                                 PlotField field,
                                 const VolumeViewState& state)
    {
        // Slices the 6 outer faces and up to 3 planes, downsamples them, and builds coloured meshes
        // With a part, its triangles are coloured instead of the outer faces
        // Only rebuilds on a new result or a change to the time step, colour map, planes or faces

        const auto& fieldValues = data->GetField(field);
        const int colormap =
            field == PlotField::RESIDUAL ? state.ResidualColorMap : state.TemperatureColorMap;

        std::array<int, 3> planeIndex;

        for (int axis = 0; axis < 3; axis++)
            planeIndex[axis] =
                Slicer::ClampIndex(fieldValues, (SliceAxis)axis, state.PlaneIndex[axis]);

        const bool upToDate = _source == data && _timeStep == data->GetTimeStep() &&
                              _field == field && _showPlane == state.ShowPlane &&
                              _planeIndex == planeIndex &&
                              _showOuterFaces == state.ShowOuterFaces && _colorMap == colormap;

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
            if (state.ShowPlane[axis] && !state.ShowOuterFaces)
            {
                const int targetNumPoints =
                    (int)((double)PLANE_POINTS * numPlanePoints[axis] / numShownPoints);

                _sliceMesh.AddSlice(slice((SliceAxis)axis, planeIndex[axis], targetNumPoints),
                                    tMin,
                                    tMax,
                                    colormap);
            }
        }

        const auto& partGeometry = config->PartGeometry;

        _partMesh.Clear();

        if (state.ShowOuterFaces && partGeometry.has_value())
        {
            _partMesh.AddPart(partGeometry.value(),
                              config->Parameters.GridSpacing,
                              fieldValues,
                              data->GetPointMask(),
                              tMin,
                              tMax,
                              colormap);
        }

        // The outer faces, ordered as Core::Faces::ALL (left, right, top, bottom, front, back)
        const std::array<std::pair<SliceAxis, int>, 6> faces = {
            std::pair{SliceAxis::X, 0},
            std::pair{SliceAxis::X, Slicer::AxisSize(fieldValues, SliceAxis::X) - 1},
            std::pair{SliceAxis::Z, Slicer::AxisSize(fieldValues, SliceAxis::Z) - 1},
            std::pair{SliceAxis::Z, 0},
            std::pair{SliceAxis::Y, 0},
            std::pair{SliceAxis::Y, Slicer::AxisSize(fieldValues, SliceAxis::Y) - 1}};

        for (std::size_t i = 0; i < faces.size(); i++)
        {
            _faceMeshes[i].Clear();

            if (state.ShowOuterFaces && !partGeometry.has_value())
            {
                _faceMeshes[i].AddSlice(
                    slice(faces[i].first, faces[i].second, FACE_POINTS), tMin, tMax, colormap);
            }
        }

        _source = data;
        _timeStep = data->GetTimeStep();
        _field = field;
        _showPlane = state.ShowPlane;
        _planeIndex = planeIndex;
        _showOuterFaces = state.ShowOuterFaces;
        _colorMap = colormap;
    }

    std::array<VolumeMesh, 6>& VolumeMeshCache::GetFaceMeshes()
    {
        return _faceMeshes;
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
