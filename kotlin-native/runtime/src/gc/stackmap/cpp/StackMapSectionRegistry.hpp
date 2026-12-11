#pragma once

#include <atomic>
#include <cstdint>
#include <mutex>
#include <vector>

#include <mach-o/loader.h>

namespace kotlin::stackMap {

struct Section {
    uint8_t* begin;
    uint8_t* end;
};

// Tracks stack map sections across loaded Mach-O images so GC can find
// roots in frames from other images without querying dyld during a scan.
class StackMapSectionRegistry {
public:
    static StackMapSectionRegistry& instance() noexcept;
    void ensureRegisteredWithDyld() noexcept;
    const std::vector<Section>& current() const noexcept;

private:
    struct Node {
        const std::vector<Section> sections;
        Node* next;
    };

    StackMapSectionRegistry();
    static void onAddImage(const mach_header* mh, intptr_t slide) noexcept;
    static void onRemoveImage(const mach_header* mh, intptr_t slide) noexcept;

    std::once_flag registration_;
    std::mutex mutex_;
    std::atomic<Node*> head_;
};

} // namespace kotlin::stackMap
