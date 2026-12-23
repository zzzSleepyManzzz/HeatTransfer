#include "HeatTransfer/Visualisation/SurfaceConditions.h"

#include <optional>

#include "HeatTransfer/Core/Faces.h"

namespace HeatTransfer::Visualisation
{
    void SurfaceConditions::ResetForPart()
    {
        _conditions.clear();
        _defaultCondition = Core::FaceBoundaryCondition::Convection(10.0, 300.0);
    }

    void SurfaceConditions::ResetForBox(const Core::BoundaryConditions& boundaryConditions)
    {
        _conditions.clear();
        _defaultCondition = Core::FaceBoundaryCondition::Insulated();

        for (std::size_t i = 0; i < Core::Faces::ALL.size(); i++)
        {
            const auto& condition = boundaryConditions.GetFace(Core::Faces::ALL[i]);

            if (condition != _defaultCondition)
            {
                _conditions[(int)i] = condition;
            }
        }
    }

    bool SurfaceConditions::IsSet(int surfaceId) const
    {
        return _conditions.contains(surfaceId);
    }

    const Core::FaceBoundaryCondition& SurfaceConditions::Get(int surfaceId) const
    {
        return IsSet(surfaceId) ? _conditions.at(surfaceId) : _defaultCondition;
    }

    Core::FaceBoundaryCondition& SurfaceConditions::GetDefault()
    {
        return _defaultCondition;
    }

    std::vector<int> SurfaceConditions::GetSetSurfaceIds() const
    {
        std::vector<int> surfaceIds;

        for (const auto& [surfaceId, condition] : _conditions)
        {
            surfaceIds.push_back(surfaceId);
        }

        return surfaceIds;
    }

    void SurfaceConditions::Set(const std::set<int>& surfaceIds,
                                const Core::FaceBoundaryCondition& condition)
    {
        for (const int surfaceId : surfaceIds)
        {
            _conditions[surfaceId] = condition;
        }
    }

    void SurfaceConditions::UseDefault(const std::set<int>& surfaceIds)
    {
        for (const int surfaceId : surfaceIds)
        {
            _conditions.erase(surfaceId);
        }
    }

    int SurfaceConditions::MoveToNewSurfaces(const std::vector<int>& oldSurfaceIds,
                                             const std::vector<int>& newSurfaceIds)
    {
        const auto newConditions = MapToNewSurfaces(oldSurfaceIds, newSurfaceIds);
        const auto mixedSurfaceIds = FindMixedSurfaces(oldSurfaceIds, newSurfaceIds, newConditions);

        SetUnmixedConditions(newConditions, mixedSurfaceIds);

        return (int)mixedSurfaceIds.size();
    }

    SurfaceConditions::OptionalConditions
    SurfaceConditions::MapToNewSurfaces(const std::vector<int>& oldSurfaceIds,
                                        const std::vector<int>& newSurfaceIds) const
    {
        OptionalConditions newConditions;

        for (std::size_t t = 0; t < newSurfaceIds.size(); t++)
        {
            newConditions.try_emplace(newSurfaceIds[t], FindSetCondition(oldSurfaceIds[t]));
        }

        return newConditions;
    }

    std::set<int>
    SurfaceConditions::FindMixedSurfaces(const std::vector<int>& oldSurfaceIds,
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

    std::optional<Core::FaceBoundaryCondition>
    SurfaceConditions::FindSetCondition(int surfaceId) const
    {
        if (!IsSet(surfaceId))
            return std::nullopt;

        return _conditions.at(surfaceId);
    }

    void SurfaceConditions::SetUnmixedConditions(const OptionalConditions& newConditions,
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
