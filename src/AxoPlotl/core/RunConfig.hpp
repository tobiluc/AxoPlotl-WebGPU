#pragma once
#include <optional>
#include <filesystem>
#include <nlohmann/json.hpp>
#include <AxoPlotl/core/AxoPlotl_fwd.hpp>

namespace AxoPlotl
{

struct Config
{
    std::function<void(Application*)> inspector_callback = [](Application*){};
    std::optional<unsigned long long> num_ticks = std::nullopt;
    bool manual_cleanup = false;
    // struct Rendering {
    //     bool headless = false;
    //     uint32_t msaa_samples = 1;
    //     NLOHMANN_DEFINE_TYPE_INTRUSIVE(Rendering, msaa_samples, headless)
    // } rendering;
    struct Font {
        std::filesystem::path file = "Inter_24pt-Regular.ttf";
        float size = 16.0f;
        NLOHMANN_DEFINE_TYPE_INTRUSIVE(Font, file, size)
    };
    struct Cursor {
        std::filesystem::path file = "AxoPlotl-Arrow-24x24.png";
        int xhot = 1;
        int yhot = 1;
        NLOHMANN_DEFINE_TYPE_INTRUSIVE(Cursor, file, xhot, yhot)
    };

    Font font = Font{.file="Inter_24pt-Regular.ttf", .size=16.0f};
    Font icon_font = Font{.file="fa-solid-900.otf", .size=16.0f}; 
    Cursor cursor;

    NLOHMANN_DEFINE_TYPE_INTRUSIVE(Config, cursor, font, icon_font, manual_cleanup)
};

}