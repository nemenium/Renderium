//
// Created by Nemesis Verstraete on 30/08/2026.
//

#pragma once
#include <vulkan/vulkan_raii.hpp>

#include "../../../include/Texture.h"
#include "Result.h"
#include "../Error.h"

namespace rhi {
template<typename Api>
struct TexelCopyTextureInfoImpl;
struct VulkanApi;
}

namespace rhi::vulkan {
class VulkanTexture;
class VulkanBuffer;
class VulkanSurface;
class VulkanCommandBuffer;
class VulkanDevice;

class VulkanQueue {
public:
    using QueueResult = renderium::Result<VulkanQueue, VulkanError>;
    static QueueResult create(VulkanDevice& device);

    [[nodiscard]] std::optional<VulkanError> submit(const VulkanCommandBuffer& commandBuffer,
        const std::vector<VulkanSurface*>& surfaces, uint32_t currentSubmitIndex) const;

    [[nodiscard]] std::optional<VulkanError> writeBuffer(const VulkanBuffer& buffer, const uint64_t bufferOffset,
        const std::span<const std::byte> data, const uint64_t dataOffset, const uint64_t size) {
        return stagingManager.writeBuffer(buffer, bufferOffset, data, dataOffset, size);
    }

    [[nodiscard]] std::optional<VulkanError> writeTexture(const TexelCopyTextureInfoImpl<VulkanApi>& destination,
        const std::span<const std::byte> data, const renderium::TexelCopyBufferLayout &dataLayout,
        const renderium::Extent3D &size) {
        return stagingManager.writeTexture(destination, data, dataLayout, size);
    }

    [[nodiscard]] const vk::raii::Queue& getQueue() const  { return queue; }
private:
    vk::raii::Queue queue = nullptr;
    std::weak_ptr<VulkanDevice> weakDevice;

    class StagingManager {
    public:
        using Result = renderium::Result<StagingManager, VulkanError>;
        static Result create(std::weak_ptr<VulkanDevice> weakDevice);

        [[nodiscard]] std::optional<VulkanError> writeBuffer(const VulkanBuffer& buffer, uint64_t bufferOffset,
        std::span<const std::byte> data, uint64_t dataOffset, uint64_t size);
        [[nodiscard]] std::optional<VulkanError> writeTexture(const TexelCopyTextureInfoImpl<VulkanApi>& destination,
            std::span<const std::byte> data, const renderium::TexelCopyBufferLayout &dataLayout,
            const renderium::Extent3D &size);
    private:
        struct StagingBuffer {
            vk::raii::DeviceMemory memory;
            vk::raii::Buffer buffer;
            void* mappedAddress;
            uint64_t lastInUseTimelineIndex; // Determines whenever it is in use
        };

        // constants
        static constexpr uint32_t allocShift = 26;
        static constexpr uint32_t allocSize = 2 << allocShift; // 64MB
        static constexpr uint32_t defaultAllocCount = 4; // The amount of buffers the staging manager begins with.
        static constexpr vk::MemoryPropertyFlags memoryProperties = vk::MemoryPropertyFlagBits::eHostVisible;
        static constexpr vk::BufferUsageFlags stagingUsages = vk::BufferUsageFlagBits::eTransferSrc;

        // logic
        static uint32_t requiredStagingBufferCount(uint64_t size);

        using BufferResult = renderium::Result<StagingBuffer, VulkanError>;
        static BufferResult createStagingBuffer(const VulkanDevice& device);
        std::vector<StagingBuffer> buffers;
        std::weak_ptr<VulkanDevice> weakDevice;
    public:
        explicit StagingManager(std::weak_ptr<VulkanDevice> device, std::vector<StagingBuffer> buffers)
            : buffers(std::move(buffers)), weakDevice(std::move(device)) {}
    };
    StagingManager stagingManager;

    explicit VulkanQueue(vk::raii::Queue queue, StagingManager stagingManager, std::weak_ptr<VulkanDevice> device)
        : queue(std::move(queue)), weakDevice(std::move(device)), stagingManager(std::move(stagingManager)) {}
};

}