//
// Created by Nemesis Verstraete on 12/12/2026.
//

#pragma once
#include <type_traits>
#include <queue>

#include "Data.h"

namespace utils {

template<typename T>
concept EnumType = std::is_enum_v<T>;

template<EnumType Enum>
struct Entry {
    Enum type;
    uint32_t offset;
};

template<EnumType Enum>
using MultimapEntry = std::pair<Enum, uint32_t>;

template<typename Container, EnumType Enum>
struct Multimap {
    Container entries; // enum and index
    Data data;

    template<typename T, typename... Args>
    T* emplaceObject(Args&&... args) {
        auto index = data.data.size();
        auto offset = alignUp(alignof(T), index);

        auto* ptr = data.emplaceObject<T>(offset, std::forward<Args>(args)...);
        if (!ptr) return nullptr;

        if constexpr (requires { entries.emplace_back(T::Type, offset); }) {
            entries.emplace_back(T::Type, offset);
        } else {
            entries.emplace(T::Type, offset);
        }
        return ptr;
    }

    template<typename T>
    const T* getObject(const uint32_t index) const {
        if (index >= entries.size()) return nullptr;
        return data.getObject<T>(entries[index].second);
    }
private:
    static uint32_t alignUp(const size_t alignment, const uint32_t offset) {
        return ((alignment - 1) + offset) & ~(alignment - 1);
    }
};

template<EnumType Enum>
using QueueMultimap = Multimap<std::queue<MultimapEntry<Enum>>, Enum>;

template<EnumType Enum>
using DataMultimap = Multimap<std::vector<MultimapEntry<Enum>>, Enum>;

}