#include "PropertyRendererSettingsBool.hpp"
#include "AxoPlotl/gui/widgets/draw_histogram.hpp"
#include <imgui.h>

namespace AxoPlotl::internal
{


PropertySettingsBool::PropertySettingsBool(OVM::PropertyStorageT<bool>* _prop, PropertyRendererBase* _renderer)
    : hist_(_prop), renderer_(_renderer)
{
    set_default_settings();
}

void PropertySettingsBool::render_ui()
{
    auto& cm = renderer_->color_map();

    int b = gui::Histogram(hist_,
               gui::HistogramOptions{
                   .colormap=&cm,
                   .pm_buttons=false
               }
            );

    if (b==0) {
        show_false_ = true;
        show_true_ = false;
        changed_ = true;
    } else if (b==1) {
        show_false_ = false;
        show_true_ = true;
        changed_ = true;
    }

    changed_ |= ImGui::Checkbox("False", &show_false_);
    ImGui::SameLine();
    changed_ |= ImGui::ColorEdit3("##FalseCol", &color_false_[0]);

    changed_ |= ImGui::Checkbox("True", &show_true_);
    ImGui::SameLine();
    changed_ |= ImGui::ColorEdit3("##TrueCol", &color_true_[0]);

    if (changed_) {
        // Update Range
        renderer_->property_filter_options().scalar_range = {
            !show_false_, show_true_
        };

        // Update Color Map
        if (show_true_ && show_false_) {
            cm.set_gradient(color_false_, color_true_);
        } else if (show_false_) {
            cm.set_single_color(color_false_);
        } else if (show_true_) {
            cm.set_single_color(color_true_);
        }
    }
    changed_ = false;
}

void PropertySettingsBool::set_default_settings() {
    renderer_->property_filter_options().filter_mode = PropFilterMode::INSIDE_RANGE;
    renderer_->property_filter_options().scalar_range = {0u, 1u};
    color_true_ = {0,1,0};
    color_false_ = {1,0,0};
    show_true_ = true;
    show_false_ = true;
    changed_ = true;
}

bool PropertySettingsBool::is_visible(size_t _index) const
{
    return (show_false_ && !hist_.data_vector()[_index]) || (show_true_ && hist_.data_vector()[_index]);
}

}
