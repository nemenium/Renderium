//
// Created by Nemesis Verstraete on 06/11/2026.
//

#pragma once
#include <type_traits>
#include <unordered_map>
#include <vector>

#include "../resource/ResourceManager.h"
#include "ResourceUses.h"

namespace track {

template<typename T>
concept Use = std::is_same_v<rhi::TextureUses, std::remove_cvref_t<T>> ||
                std::is_same_v<rhi::BufferUses, std::remove_cvref_t<T>>;

template<Use T>
struct Merge {
    T begin;
    T end;
};

template<Use T>
using BeginUses = std::vector<std::pair<resource::ResourceId, T>>;

template<Use T>
class ScopeTracker {
public:
    ScopeTracker() = default;
    void addUsage(resource::ResourceId id, T beginUsage, T endUsage);
    void addBeginUsage(resource::ResourceId id, T usage);
    void setEndUsage(resource::ResourceId id, T usage);
    const std::unordered_map<resource::ResourceId, Merge<T>>& getChanges() const { return changes; }
    bool hasUsage(resource::ResourceId id);
private:
    std::unordered_map<resource::ResourceId, Merge<T>> changes;
};

}