#pragma once
#include <cstddef>

namespace AxoPlotl::internal
{

class PropertySettingsBase
{
public:
    virtual void render_ui() = 0;
    virtual void set_default_settings() = 0;
    virtual bool is_visible(size_t _index) const = 0;
};

}
