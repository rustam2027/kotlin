#pragma once

#include "RootsInfo.hpp"
#include "StackMapSectionRegistry.hpp"

#include <cstdint>
#include <vector>

namespace kotlin::stackMap {

class DeltaMainStackMap {
public:
    DeltaMainStackMap() noexcept;
    DeltaMainStackMap(uint8_t* begin, uint8_t* end) noexcept : DeltaMainStackMap(std::vector<Section>{{begin, end}}) {}
    explicit DeltaMainStackMap(std::vector<Section> sections) noexcept;

    bool tryGetRootsInfo(const uint64_t* fp, uintptr_t pc, RootsInfo& rootsInfo) const;

private:
    std::vector<Section> explicitSections_;
};

} // namespace kotlin::stackMap
