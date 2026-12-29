#pragma once

#include <memory>
#include <string>

#include "HeatTransfer/Core/Tensor3d.h"

namespace HeatTransfer::IO
{
    struct PointField
    {
        std::string Name;
        std::shared_ptr<const Core::Tensor3d> Values;
    };
}
