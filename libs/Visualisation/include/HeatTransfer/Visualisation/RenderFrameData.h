#pragma once

#include <algorithm>
#include <cmath>
#include <memory>
#include <vector>

#include "HeatTransfer/Core/TrackingMetric.h"

#include "HeatTransfer/SimulationRunner/SimulationOutput.h"

#include "HeatTransfer/Visualisation/ConvergenceMetric.h"
#include "HeatTransfer/Visualisation/PlotField.h"
#include "HeatTransfer/Visualisation/PlotSeries.h"

namespace HeatTransfer::Visualisation
{
    class RenderFrameData
    {
    public:
        RenderFrameData(std::shared_ptr<HeatTransfer::SimulationRunner::SimulationOutput> output);

        const Core::Tensor3d& GetField(PlotField field);
        double GetFieldMin(PlotField field);
        double GetFieldMax(PlotField field);

        const Core::Tensor3d& GetPointMask();
        bool HasEmptyCells();

        int GetTimeStep();
        int GetNumberOfTimeSteps();
        void SetTimeStep(int timeStep);

        const PlotSeries& GetIterations();
        const PlotSeries& GetConvergence(ConvergenceMetric metric, Core::TrackingMetric statistic);

    private:
        std::shared_ptr<Core::Tensor3d> _temperature;
        std::shared_ptr<Core::Tensor3d> _residual;

        std::vector<std::shared_ptr<Core::Tensor3d>> _temperatureSnapshots;
        std::vector<std::shared_ptr<Core::Tensor3d>> _residualSnapshots;
        std::shared_ptr<Core::Tensor3d> _pointMask;
        bool _hasEmptyCells;
        int _snapshotStride;
        std::shared_ptr<Core::Tensor3d> _snapshotPointMask;
        Core::Tensor3d::Dimensions _dimensions;
        int _timeStep;

        double _temperature_min;
        double _temperature_max;

        double _residual_min;
        double _residual_max;

        PlotSeries _iterations;

        PlotSeries _maxErrors;
        PlotSeries _meanErrors;
        PlotSeries _rmsErrors;

        PlotSeries _maxResiduals;
        PlotSeries _meanResiduals;
        PlotSeries _rmsResiduals;

        void ComputeFieldRanges();
        void PopulateTimeStepFields();
        Core::Tensor3d UpsampleSnapshot(const Core::Tensor3d& snapshot);
        void
        PopulateConvergenceSeries(const HeatTransfer::SimulationRunner::SimulationOutput& output);
        static void ComputeRange(PlotSeries& series);
    };
}
