//
// Created by Nemesis Verstraete on 12/12/2026.
//

#pragma once
#include <type_traits>
#include <vector>
#include <version>
#include <new>

namespace utils {

struct Data {
    std::vector<std::byte> data;

    template<typename T, typename... Args>
    T* emplaceObject(const uint32_t offset, Args&&... args) {
#if defined(__cpp_lib_is_implicit_lifetime) && __cpp_lib_is_implicit_lifetime >= 202302L
        static_assert(std::is_implicit_lifetime_v<T>, "Renderium internal error: T must be an implicit-lifetime type!");
#else
        static_assert(std::is_trivially_destructible_v<T>, "Renderium internal error: T must be trivially destructible!");
#endif

        const auto requiredSize = static_cast<size_t>(offset) + sizeof(T);
        if (data.size() < requiredSize) {
            data.resize(requiredSize);
        }

        void* ptr = data.data() + offset;

        if (reinterpret_cast<std::uintptr_t>(ptr) % alignof(T) != 0) return nullptr;
        return ::new(ptr) T(std::forward<Args>(args)...);
    }

    template<typename T>
    T* getObject(const uint32_t offset) const {
#if defined(__cpp_lib_is_implicit_lifetime) && __cpp_lib_is_implicit_lifetime >= 202302L
        static_assert(std::is_implicit_lifetime_v<T>, "Renderium internal error: T must be an implicit-lifetime type!");
#else
        static_assert(std::is_trivially_destructible_v<T>, "Renderium internal error: T must be trivially destructible!");
#endif

        if (offset > data.size() || data.size() - offset < sizeof(T)) return nullptr; // offset too large

        const void* ptr = data.data() + offset;
        if (reinterpret_cast<std::uintptr_t>(ptr) % alignof(T) != 0) return nullptr;
        return std::launder(static_cast<const T*>(ptr));
    }
};

}