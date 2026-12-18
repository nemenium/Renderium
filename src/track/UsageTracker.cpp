//
// Created by Nemesis Verstraete on 06/11/2026.
//

#include "UsageTracker.h"

#include "Texture.h"

#include <ranges>

namespace track {

template<Use T>
UsageTracker<T>::UsageTracker(const uint32_t reservedSize) {
    usages.reserve(reservedSize);
}

template<Use T>
void UsageTracker<T>::add(resource::ResourceId id) {
    std::lock_guard guard(lock);
    usages.try_emplace(id, static_cast<T>(0));
}

template<Use T>
void UsageTracker<T>::merge(const ScopeTracker<T>& scope) {
    std::lock_guard guard(lock);
    const auto& changes = scope.getChanges();
    for (const auto& [id, change] : changes) {
        if (change.begin == change.end || !usages.contains(id)) continue; // skip if no changes were made
        auto& usage = usages.at(id);
        usages.at(id) = change.end;
    }
}

template<Use T>
auto UsageTracker<T>::get(resource::ResourceId id) -> std::optional<T> {
    std::lock_guard guard(lock);
    if (!usages.contains(id)) return std::nullopt;
    return usages.at(id);
}

template<Use T>
void UsageTracker<T>::remove(resource::ResourceId id) {
    std::lock_guard guard(lock);
    if (!usages.contains(id)) return;
    usages.erase(id);
}

template class UsageTracker<rhi::BufferUses>;
template class UsageTracker<rhi::TextureUses>;

}