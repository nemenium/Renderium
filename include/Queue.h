//
// Created by Nemesis Verstraete on 13/08/2026.
//

#pragma once

#include <vector>
#include <memory>
#include <span>

#include "Pass.h"
#include "../src/resource/ResourceManager.h"

namespace rhi {
template<typename Api>
class QueueImpl;
template<typename Api>
class InstanceImpl;
template<typename Api>
class DeviceImpl;
}

namespace renderium {
struct Extent3D;
struct TexelCopyBufferLayout;
class Buffer;
struct TexelCopyTextureInfo;
class Device;
enum class RequestError;
class CommandBuffer;

class Queue {
public:
    void submit(const std::vector<std::reference_wrapper<const CommandBuffer>>& commandBuffers) const;
    void submit(const CommandBuffer& commandBuffer) const;

    // size 0 is default
    void writeBuffer(const Buffer& buffer, uint64_t bufferOffset, std::span<const std::byte> data,
        uint64_t dataOffset = 0, uint64_t size = 0) const;
    void writeTexture(const TexelCopyTextureInfo& destination, std::span<const std::byte> data,
        const TexelCopyBufferLayout& dataLayout, const Extent3D& size) const;
private:
    struct Impl {
        virtual ~Impl() = default;

        virtual void submit(const std::vector<std::reference_wrapper<const CommandBuffer>>& commandBuffers) = 0;

        virtual void writeBuffer(const detail::Resource& buffer, uint64_t bufferOffset, std::span<const std::byte> data,
            uint64_t dataOffset, uint64_t size) = 0;
        virtual void writeTexture(const TexelCopyTextureInfo& destination, std::span<const std::byte> data,
            const TexelCopyBufferLayout& dataLayout, const Extent3D& size) = 0;
    };
    std::shared_ptr<Impl> impl;

    explicit Queue(std::shared_ptr<Impl> impl) : impl(std::move(impl)) {}
    template<typename Api>
    friend class rhi::QueueImpl;
    template<typename Api>
    friend class rhi::InstanceImpl;
    template<typename Api>
    friend class rhi::DeviceImpl;
    friend class Instance;
    friend class Device;
};

}
