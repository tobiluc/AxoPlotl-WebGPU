#pragma once
#include <AxoPlotl/typedefs/glm.hpp>
#include <iostream>

/**
 * Mirrors assets/shaders/includes/properties.wgsl
 */

namespace AxoPlotl::internal
{

enum class PropValueMode : uint32_t
{
    NOPROP = 0u,
    SCALAR = 1u,
    VEC3 = 2u,
    MAT3x3 = 3u
};
static_assert(sizeof(PropValueMode) == 4);

enum class PropFilterMode : uint32_t
{
    NONE = 0u,
    INSIDE_RANGE = 1u,
    IS_NAN = 2u,
    IS_INF = 3u
};
static_assert(sizeof(PropFilterMode) == 4);

struct PropFilterOptions
{
    alignas(16) PropValueMode value_mode = PropValueMode::NOPROP;
    alignas(16) PropFilterMode filter_mode = PropFilterMode::NONE;
    alignas(16) uint32_t invert = 0;
    alignas(16) Vec2 scalar_range = {-1,1};
    alignas(16) glm::vec<2,uint32_t> scalar_incl = {1,1};

    void set_default() {
        *this = PropFilterOptions();
    }
};
static_assert(sizeof(PropFilterOptions) == 80);
static_assert(offsetof(PropFilterOptions, value_mode) == 0);
static_assert(offsetof(PropFilterOptions, filter_mode) == 16);
static_assert(offsetof(PropFilterOptions, invert) == 32);
static_assert(offsetof(PropFilterOptions, scalar_range) == 48);
static_assert(offsetof(PropFilterOptions, scalar_incl) == 64);
static_assert(alignof(PropFilterOptions) == 16);

template<typename Scalar>
bool matches(const Scalar& _value, const PropFilterOptions& _opt) {
    bool res = false;
    switch (_opt.filter_mode) {
    case PropFilterMode::NONE: {
        return true;
        break;
    }
    case PropFilterMode::INSIDE_RANGE: {
        res = _value >= _opt.scalar_range[0] && _value <= _opt.scalar_range[1]; 
        break;
    }
    case PropFilterMode::IS_NAN: {
        res = std::isnan(_value);
        break;
    }
    case PropFilterMode::IS_INF: {
        res = std::isinf(_value);
        break;
    }
    default: break;
    }
    return _opt.invert? !res : res;
}

using PropContainer = float;

}
