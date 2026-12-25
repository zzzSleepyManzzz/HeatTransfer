#include "HeatTransfer/Visualisation/PartConditions.h"

#include <optional>

namespace HeatTransfer::Visualisation
{
    void PartConditions::ResetForPart(const Core::BoundaryConditions& boundaryConditions)
    {
        _conditions.clear();
        _defaultCondition = Core::SurfaceCondition::Default();

        for (std::size_t i = 0; i < boundaryConditions.SurfaceConditions.size(); i++)
        {
            const auto& condition = boundaryConditions.SurfaceConditions[i];

            if (condition != _defaultCondition)
            {
                _conditions[(int)i] = condition;
            }
        }
    }

    bool PartConditions::IsSet(int surfaceId) const
    {
        return _conditions.contains(surfaceId);
    }

    const Core::SurfaceCondition& PartConditions::Get(int surfaceId) const
    {
        return IsSet(surfaceId) ? _conditions.at(surfaceId) : _defaultCondition;
    }

    Core::SurfaceCondition& PartConditions::GetDefault()
    {
        return _defaultCondition;
    }

    Core::BoundaryConditions PartConditions::BuildBoundaryConditions(const PartData& partData) const
    {
        Core::BoundaryConditions boundaryConditions;
        boundaryConditions.SurfaceIds = partData.GetSurfaceIds();

        for (int surfaceId = 0; surfaceId < (int)partData.GetSurfaces().size(); surfaceId++)
        {
            boundaryConditions.SurfaceConditions.push_back(Get(surfaceId));
        }

        return boundaryConditions;
    }

    std::vector<int> PartConditions::GetSetSurfaceIds() const
    {
        std::vector<int> surfaceIds;

        for (const auto& [surfaceId, condition] : _conditions)
        {
            surfaceIds.push_back(surfaceId);
        }

        return surfaceIds;
    }

    void PartConditions::Set(const std::set<int>& surfaceIds,
                             const Core::SurfaceCondition& condition)
    {
        for (const int surfaceId : surfaceIds)
        {
            _conditions[surfaceId] = condition;
        }
    }

    void PartConditions::UseDefault(const std::set<int>& surfaceIds)
    {
        for (const int surfaceId : surfaceIds)
        {
            _conditions.erase(surfaceId);
        }
    }

    int PartConditions::MoveToNewSurfaces(const std::vector<int>& oldSurfaceIds,
                                          const std::vector<int>& newSurfaceIds)
    {
        const auto newConditions = MapToNewSurfaces(oldSurfaceIds, newSurfaceIds);
        const auto mixedSurfaceIds = FindMixedSurfaces(oldSurfaceIds, newSurfaceIds, newConditions);

        SetUnmixedConditions(newConditions, mixedSurfaceIds);

        return (int)mixedSurfaceIds.size();
    }

    PartConditions::OptionalConditions
    PartConditions::MapToNewSurfaces(const std::vector<int>& oldSurfaceIds,
                                     const std::vector<int>& newSurfaceIds) const
    {
        OptionalConditions newConditions;

        for (std::size_t t = 0; t < newSurfaceIds.size(); t++)
        {
            newConditions.try_emplace(newSurfaceIds[t], FindSetCondition(oldSurfaceIds[t]));
        }

        return newConditions;
    }

    std::set<int> PartConditions::FindMixedSurfaces(const std::vector<int>& oldSurfaceIds,
                                                    const std::vector<int>& newSurfaceIds,
                                                    const OptionalConditions& newConditions) const
    {
        std::set<int> mixedSurfaceIds;

        for (std::size_t t = 0; t < newSurfaceIds.size(); t++)
        {
            if (newConditions.at(newSurfaceIds[t]) != FindSetCondition(oldSurfaceIds[t]))
            {
                mixedSurfaceIds.insert(newSurfaceIds[t]);
            }
        }

        return mixedSurfaceIds;
    }

    std::optional<Core::SurfaceCondition> PartConditions::FindSetCondition(int surfaceId) const
    {
        if (!IsSet(surfaceId))
            return std::nullopt;

        return _conditions.at(surfaceId);
    }

    void PartConditions::SetUnmixedConditions(const OptionalConditions& newConditions,
                                              const std::set<int>& mixedSurfaceIds)
    {
        _conditions.clear();

        for (const auto& [surfaceId, condition] : newConditions)
        {
            if (condition.has_value() && !mixedSurfaceIds.contains(surfaceId))
            {
                _conditions[surfaceId] = condition.value();
            }
        }
    }
}
