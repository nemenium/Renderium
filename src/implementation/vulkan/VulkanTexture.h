//
// Created by Nemesis Verstraete on 02/10/2026.
//

#pragma once
#include <functional>
#include <utility>
#include <vulkan/vulkan_raii.hpp>

#include "VulkanDevice.h"
#include "VulkanSurface.h"

namespace renderium {
struct TextureDescriptor;
struct TextureViewDescriptor;
}

namespace rhi::vulkan {

class VulkanTextureView {
public:
    // static VulkanTextureView create(const vk::raii::Image& image, const renderium::TextureViewDescriptor& descriptor);
private:
    explicit VulkanTextureView(std::shared_ptr<vk::raii::ImageView> view) : view(std::move(view)) {}
    std::shared_ptr<vk::raii::ImageView> view;

    friend class VulkanTexture;
    friend class VulkanSurface;
    friend class VulkanConversion;
};

class VulkanTexture {
public:
    VulkanTexture(const VulkanTexture&) = delete;
    VulkanTexture& operator=(const VulkanTexture&) = delete;

    VulkanTexture(VulkanTexture&& other) noexcept
        : destructCallback(std::move(other.destructCallback)), image(other.image),
          device(std::move(other.device)), swapChainContext(std::move(other.swapChainContext)), poolIdx(other.poolIdx),
          nodeIdx(other.nodeIdx), memoryType(other.memoryType) {
        other.destructCallback = {};
    }
    VulkanTexture& operator=(VulkanTexture&&) = delete;

    ~VulkanTexture();

    using TextureViewResult = renderium::Result<VulkanTextureView, VulkanError>;
    [[nodiscard]] TextureViewResult createView(const renderium::TextureViewDescriptor& descriptor) const;

    [[nodiscard]] vk::Format getFormat() const { return format; }

    static constexpr vk::MemoryPropertyFlags memoryProperties = vk::MemoryPropertyFlagBits::eDeviceLocal;
private:
    explicit VulkanTexture(std::shared_ptr<VulkanDevice> device, const vk::Format format,
        std::function<void(uint32_t, uint32_t, uint32_t)> destructCallback, const MemoryAllocation& allocation,
        const vk::Image image, std::unique_ptr<SynchronizationContext> swapChainContext)
        : destructCallback(std::move(destructCallback)), image(image), format(format),
        device(std::move(device)), swapChainContext(std::move(swapChainContext)), poolIdx(allocation.poolIndex),
        nodeIdx(allocation.nodeIndex), memoryType(allocation.memoryType) {}

    // for normal texture
    explicit VulkanTexture(std::shared_ptr<VulkanDevice> device, const vk::Format format,
        std::function<void(uint32_t, uint32_t, uint32_t)> destructCallback, const MemoryAllocation& allocation,
        const vk::Image image) :
        VulkanTexture(std::move(device), format, std::move(destructCallback), allocation, image, nullptr) {}

    // for swapchain texture
    explicit VulkanTexture(std::shared_ptr<VulkanDevice> device, const vk::Format format, const vk::Image image,
        std::unique_ptr<SynchronizationContext> swapChainContext)
        : VulkanTexture(std::move(device), format, {}, {}, image, std::move(swapChainContext)) {}

    std::function<void(uint32_t, uint32_t, uint32_t)> destructCallback;
    vk::Image image;
    vk::Format format;
    std::shared_ptr<VulkanDevice> device;

    // if it is a swapchain texture
    std::unique_ptr<SynchronizationContext> swapChainContext;

    // if it is a regular texture
    const uint32_t poolIdx, nodeIdx, memoryType;

    friend class VulkanDevice;
    friend class VulkanSurface;
    friend class VulkanCommandBuffer;
};

}