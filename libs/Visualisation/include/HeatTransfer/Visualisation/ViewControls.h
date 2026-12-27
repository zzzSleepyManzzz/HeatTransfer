#pragma once

namespace HeatTransfer::Visualisation
{
    class ViewControls
    {
    public:
        ViewControls() = delete;

        static void Create(bool& resetZoom, float& viewScale);
    };
}
