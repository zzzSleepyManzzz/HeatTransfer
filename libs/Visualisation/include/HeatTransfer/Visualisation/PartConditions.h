#pragma once

#include <map>
#include <optional>
#include <set>
#include <vector>

#include "HeatTransfer/Core/BoundaryConditions.h"
#include "HeatTransfer/Core/SurfaceCondition.h"

#include "HeatTransfer/Visualisation/PartData.h"

namespace HeatTransfer::Visualisation
{
    class PartConditions
    {
    public:
        void ResetForPart(const Core::BoundaryConditions& boundaryConditions);

        bool IsSet(int surfaceId) const;
        const Core::SurfaceCondition& Get(int surfaceId) const;
        Core::SurfaceCondition& GetDefault();
        Core::BoundaryConditions BuildBoundaryConditions(const PartData& partData) const;
        std::vector<int> GetSetSurfaceIds() const;

        void Set(const std::set<int>& surfaceIds, const Core::SurfaceCondition& condition);
        void UseDefault(const std::set<int>& surfaceIds);

        int MoveToNewSurfaces(const std::vector<int>& oldSurfaceIds,
                              const std::vector<int>& newSurfaceIds);

    private:
        using OptionalConditions = std::map<int, std::optional<Core::SurfaceCondition>>;

        std::map<int, Core::SurfaceCondition> _conditions;
        Core::SurfaceCondition _defaultCondition;

        OptionalConditions MapToNewSurfaces(const std::vector<int>& oldSurfaceIds,
                                            const std::vector<int>& newSurfaceIds) const;

        std::set<int> FindMixedSurfaces(const std::vector<int>& oldSurfaceIds,
                                        const std::vector<int>& newSurfaceIds,
                                        const OptionalConditions& newConditions) const;

        std::optional<Core::SurfaceCondition> FindSetCondition(int surfaceId) const;

        void SetUnmixedConditions(const OptionalConditions& newConditions,
                                  const std::set<int>& mixedSurfaceIds);
    };
}
