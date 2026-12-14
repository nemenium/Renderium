//
// Created by Nemesis Verstraete on 06/11/2026.
//

#include "ScopeTracker.h"
#include <ranges>

namespace track {
template<Use T>
void ScopeTracker<T>::addUsage(resource::ResourceId id, T beginUsage, T endUsage) {
    changes.insert_or_assign(id, Merge<T>{beginUsage, endUsage});
}

template<Use T>
void ScopeTracker<T>::addBeginUsage(resource::ResourceId id, T usage) {
    changes[id].begin = usage;
}

template<Use T>
void ScopeTracker<T>::setEndUsage(resource::ResourceId id, T usage) {
    if (!changes.contains(id)) return;
    changes.at(id).end = usage;
}

template<Use T>
bool ScopeTracker<T>::hasUsage(resource::ResourceId id) {
    return changes.contains(id);
}

template class ScopeTracker<rhi::TextureUses>;
template class ScopeTracker<rhi::BufferUses>;

}