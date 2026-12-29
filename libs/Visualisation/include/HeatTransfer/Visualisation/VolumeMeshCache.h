#pragma once

#include <array>
#include <memory>

#include "HeatTransfer/SimulationRunner/SimulationConfig.h"

#include "HeatTransfer/Visualisation/PlotField.h"
#include "HeatTransfer/Visualisation/RenderFrameData.h"
#include "HeatTransfer/Visualisation/VolumeMesh.h"
#include "HeatTransfer/Visualisation/VolumeViewState.h"

namespace HeatTransfer::Visualisation
{
    class VolumeMeshCache
    {
    public:
        void Update(std::shared_ptr<RenderFrameData> data,
                    std::shared_ptr<const SimulationRunner::SimulationConfig> config,
                    PlotField field,
                    const VolumeViewState& state);

        VolumeMesh& GetPartMesh();
        VolumeMesh& GetSliceMesh();

    private:
        static constexpr int PLANE_POINTS = 12000;

        VolumeMesh _partMesh;
        VolumeMesh _sliceMesh;

        // What the meshes were last built from
        std::shared_ptr<RenderFrameData> _source;
        int _timeStep;
        PlotField _field = PlotField::TEMPERATURE;
        std::array<bool, 3> _showPlane = {};
        std::array<int, 3> _planeIndex = {};
        bool _showSurface = false;
        int _colorMap = -1;

        static std::array<int, 3> ClampPlaneIndices(const Core::Tensor3d& fieldValues,
                                                    const VolumeViewState& state);
        bool IsUpToDate(std::shared_ptr<RenderFrameData> data,
                        PlotField field,
                        const VolumeViewState& state,
                        const std::array<int, 3>& planeIndex,
                        int colormap) const;
        void BuildSliceMesh(std::shared_ptr<RenderFrameData> data,
                            PlotField field,
                            const VolumeViewState& state,
                            const std::array<int, 3>& planeIndex,
                            int colormap);
        void BuildPartMesh(std::shared_ptr<RenderFrameData> data,
                           std::shared_ptr<const SimulationRunner::SimulationConfig> config,
                           PlotField field,
                           const VolumeViewState& state,
                           int colormap);
    };
}
