#define WEBGPU_CPP_IMPLEMENTATION
#include <AxoPlotl/AxoPlotl.hpp>
#include <AxoPlotl/core/Application.hpp>
#include <mach/task_info.h>
#include <mach/mach.h>

namespace AxoPlotl
{

AxoPlotl::Application& AxoPlotl() {
    static AxoPlotl::Application axoplotl;
    return axoplotl;
}

float memory_usage_mb()
{
    mach_task_basic_info info{};
    mach_msg_type_number_t count = MACH_TASK_BASIC_INFO_COUNT;
    kern_return_t result = task_info(
        mach_task_self(),
        MACH_TASK_BASIC_INFO,
        reinterpret_cast<task_info_t>(&info),
        &count
    );
    if (result != KERN_SUCCESS) {return -1.0f;}
    return static_cast<float>(info.resident_size / (1024.0 * 1024.0));
}

}
