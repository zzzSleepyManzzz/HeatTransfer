#pragma once

#include <map>
#include <optional>
#include <set>
#include <vector>

#include "HeatTransfer/Core/BoundaryConditions.h"
#include "HeatTransfer/Core/FaceBoundaryCondition.h"

namespace HeatTransfer::Visualisation
{
    class SurfaceConditions
    {
    public:
        void ResetForPart();
        void ResetForBox(const Core::BoundaryConditions& boundaryConditions);

        bool IsSet(int surfaceId) const;
        const Core::FaceBoundaryCondition& Get(int surfaceId) const;
        Core::FaceBoundaryCondition& GetDefault();
        std::vector<int> GetSetSurfaceIds() const;

        void Set(const std::set<int>& surfaceIds, const Core::FaceBoundaryCondition& condition);
        void UseDefault(const std::set<int>& surfaceIds);

        int MoveToNewSurfaces(const std::vector<int>& oldSurfaceIds,
                              const std::vector<int>& newSurfaceIds);

    private:
        using OptionalConditions = std::map<int, std::optional<Core::FaceBoundaryCondition>>;

        std::map<int, Core::FaceBoundaryCondition> _conditions;
        Core::FaceBoundaryCondition _defaultCondition;

        OptionalConditions MapToNewSurfaces(const std::vector<int>& oldSurfaceIds,
                                            const std::vector<int>& newSurfaceIds) const;

        std::set<int> FindMixedSurfaces(const std::vector<int>& oldSurfaceIds,
                                        const std::vector<int>& newSurfaceIds,
                                        const OptionalConditions& newConditions) const;

        std::optional<Core::FaceBoundaryCondition> FindSetCondition(int surfaceId) const;

        void SetUnmixedConditions(const OptionalConditions& newConditions,
                                  const std::set<int>& mixedSurfaceIds);
    };
}
