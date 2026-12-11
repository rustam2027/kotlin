#include "StackMapSectionRegistry.hpp"

#include <algorithm>
#include <utility>

#include <mach-o/dyld.h>
#include <mach-o/getsect.h>

namespace kotlin::stackMap {

StackMapSectionRegistry::StackMapSectionRegistry() : head_(new Node{{}, nullptr}) {}

StackMapSectionRegistry& StackMapSectionRegistry::instance() noexcept {
    // Dyld remove callbacks outlive static destruction; there is no deregister API.
    static auto* registry = new StackMapSectionRegistry();
    return *registry;
}

void StackMapSectionRegistry::ensureRegisteredWithDyld() noexcept {
    std::call_once(registration_, [] {
        // Registration pins the runtime image for the process lifetime; dyld has no deregister API.
        _dyld_register_func_for_add_image(&StackMapSectionRegistry::onAddImage);
        _dyld_register_func_for_remove_image(&StackMapSectionRegistry::onRemoveImage);
    });
}

const std::vector<Section>& StackMapSectionRegistry::current() const noexcept {
    Node* node = head_.load(std::memory_order_acquire);
    return node->sections;
}

void StackMapSectionRegistry::onAddImage(const mach_header* mh, intptr_t) noexcept {
    unsigned long size = 0;
    uint8_t* begin = getsectiondata(reinterpret_cast<const mach_header_64*>(mh), "__LLVM_STACKMAPS", "__llvm_stackmaps", &size);
    if (begin == nullptr) return;
    auto& registry = instance();
    std::lock_guard lock(registry.mutex_);
    Node* old = registry.head_.load(std::memory_order_relaxed);
    std::vector<Section> sections = old->sections;
    sections.push_back({begin, begin + size});
    Node* node = new Node{std::move(sections), old};
    registry.head_.store(node, std::memory_order_release);
}

void StackMapSectionRegistry::onRemoveImage(const mach_header* mh, intptr_t) noexcept {
    // Images with live Kotlin frames must not be unloaded; this only removes unmapped sections from the registry.
    unsigned long size = 0;
    uint8_t* begin = getsectiondata(reinterpret_cast<const mach_header_64*>(mh), "__LLVM_STACKMAPS", "__llvm_stackmaps", &size);
    if (begin == nullptr) return;
    auto& registry = instance();
    std::lock_guard lock(registry.mutex_);
    Node* old = registry.head_.load(std::memory_order_relaxed);
    std::vector<Section> sections = old->sections;
    sections.erase(std::remove_if(sections.begin(), sections.end(), [begin](const Section& section) { return section.begin == begin; }),
            sections.end());
    Node* node = new Node{std::move(sections), old};
    registry.head_.store(node, std::memory_order_release);
}

} // namespace kotlin::stackMap
