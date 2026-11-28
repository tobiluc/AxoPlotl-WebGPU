#pragma once

// #define FONT_ICON_FILE_NAME_FAR AXOPLOTL_FONTS_DIR "fa-regular-400.otf"
// #define FONT_ICON_FILE_NAME_FAS AXOPLOTL_FONTS_DIR "fa-solid-900.otf"
#include "IconsFontAwesome7.h"
#include <filesystem>
#include <AxoPlotl/core/RunConfig.hpp>

namespace AxoPlotl::gui
{

void load_fonts(const Config::Font& _font_config,
                const Config::Font& _icon_config);

}
