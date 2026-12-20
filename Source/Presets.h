#pragma once

#include <utility>
#include <vector>

namespace y2k
{
/** A factory preset lists only the parameters that differ from the defaults (values in real units, choices as indices). */
struct FactoryPreset
{
    const char* name;
    std::vector<std::pair<const char*, float>> values;
};

const std::vector<FactoryPreset>& getFactoryPresets();
inline int getNumFactoryPresets() { return (int) getFactoryPresets().size(); }
} // namespace y2k
