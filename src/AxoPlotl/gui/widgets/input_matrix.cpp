#include "input_matrix.hpp"
#include <imgui.h>

namespace AxoPlotl::gui
{

bool Matrix(
    const char* _name,
    uint32_t _n_rows, uint32_t _n_cols,
    float* _values)
{
    bool changed = false;
    ImGui::PushItemWidth(60.0f);
    ImGui::Text("%s", _name);
    for (uint32_t row = 0; row < _n_rows; ++row) {
        for (uint32_t col = 0; col < _n_cols; ++col) {
            uint32_t idx = row*_n_cols + col;
            ImGui::PushID(idx);
            changed |= ImGui::InputFloat("##xx", &_values[idx]);
            if (col+1 < _n_cols) {ImGui::SameLine();}
            ImGui::PopID();
        }
    }
    ImGui::PopItemWidth();
    return changed;
}

}
