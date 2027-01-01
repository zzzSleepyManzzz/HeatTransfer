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

        const Core::Tensor3d& GetField(PlotField field) const;
        double GetFieldMin(PlotField field) const;
        double GetFieldMax(PlotField field) const;

        const Core::Tensor3d& GetPointMask() const;

        int GetTimeStep() const;
        int GetNumberOfTimeSteps() const;
        void SetTimeStep(int timeStep);

        const PlotSeries& GetIterations() const;
        const PlotSeries& GetConvergence(ConvergenceMetric metric,
                                         Core::TrackingMetric statistic) const;

    private:
        static constexpr double RESIDUAL_LOG_DECADES = 4.0;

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

        double _temperatureMin;
        double _temperatureMax;

        double _residualMin;
        double _residualMax;

        PlotSeries _iterations;

        PlotSeries _maxErrors;
        PlotSeries _meanErrors;
        PlotSeries _rmsErrors;

        PlotSeries _maxResiduals;
        PlotSeries _meanResiduals;
        PlotSeries _rmsResiduals;

        void ComputeFieldRanges();
        Core::Tensor3d ToLogScale(Core::Tensor3d residual) const;
        void PopulateTimeStepFields();
        Core::Tensor3d UpsampleSnapshot(const Core::Tensor3d& snapshot);
        void
        PopulateConvergenceSeries(const HeatTransfer::SimulationRunner::SimulationOutput& output);
        static void ComputeRange(PlotSeries& series);
    };
}
