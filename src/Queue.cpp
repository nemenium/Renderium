//
// Created by Nemesis Verstraete on 13/11/2026.
//

#include "Queue.h"

#include <vector>

#include "Buffer.h"
#include "CommandBuffer.h"
#include "Texture.h"

namespace renderium {

void Queue::submit(const std::vector<std::reference_wrapper<const CommandBuffer>>& commandBuffers) const {
    for (const auto& commandBuffer : commandBuffers) {
        if (!commandBuffer.get().impl) return; // bad command buffer
    }
    impl->submit(commandBuffers);
}

void Queue::submit(const CommandBuffer &commandBuffer) const {
    if (!commandBuffer.impl) return;
    impl->submit({commandBuffer});
}

void Queue::writeBuffer(const Buffer &buffer, const uint64_t bufferOffset, const std::span<const std::byte> data,
    const uint64_t dataOffset, const uint64_t size) const {
    if (!buffer.resource) return;
    impl->writeBuffer(*buffer.resource, bufferOffset, data, dataOffset, size);
}

void Queue::writeTexture(const TexelCopyTextureInfo &destination, const std::span<const std::byte> data,
    const TexelCopyBufferLayout &dataLayout, const Extent3D &size) const {
    if (!destination.texture.resource) return; // texture could have been moved, which could throw a seg fault!
    impl->writeTexture(destination, data, dataLayout, size);
}

}