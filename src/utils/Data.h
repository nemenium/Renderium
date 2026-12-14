//
// Created by Nemesis Verstraete on 12/12/2026.
//

#pragma once
#include <memory>
#include <type_traits>
#include <vector>
#include <new>

namespace utils {

struct Data {
    std::vector<std::byte> data;

    template<typename T, typename... Args>
    T* emplaceObject(const uint32_t offset, Args&&... args) {
        static_assert(std::is_implicit_lifetime_v<T>, "Renderium internal error: T must be an implicit-lifetime type!");

        if (offset > data.size() || data.size() - offset < sizeof(T)) return nullptr; // offset too large
        void* ptr = data.data() + offset;

        if (reinterpret_cast<std::uintptr_t>(ptr) % alignof(T) != 0) return nullptr;
        return ::new(ptr) T(std::forward<Args>(args)...);
    }

    template<typename T>
    T* getObject(const uint32_t offset) {
        static_assert(std::is_implicit_lifetime_v<T>, "Renderium internal error: T must be an implicit-lifetime type!");

        if (offset > data.size() || data.size() - offset < sizeof(T)) return nullptr; // offset too large

        void* ptr = data.data() + offset;
        if (reinterpret_cast<std::uintptr_t>(ptr) % alignof(T) != 0) return nullptr;
        return std::launder(static_cast<T*>(ptr));
    }
};

}