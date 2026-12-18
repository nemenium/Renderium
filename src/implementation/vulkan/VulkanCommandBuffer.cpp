//
// Created by Nemesis Verstraete on 09/11/2026.
//

#include "VulkanCommandBuffer.h"

#include "../Error.h"
#include "VulkanDevice.h"
#include "VulkanPipeline.h"
#include "VulkanTexture.h"


namespace rhi::vulkan {

VulkanCommandPool::CommandPoolResult VulkanCommandPool::create(std::weak_ptr<VulkanDevice> weakDevice,
    const uint32_t queueFamilyIndex) {
    auto device = weakDevice.lock();
    if (!device) return CommandPoolResult::err(VulkanError::InvalidArgument);

    const vk::CommandPoolCreateInfo poolInfo {
        .queueFamilyIndex = queueFamilyIndex
    };


    auto [poolResult, pool] = device->getDevice().createCommandPool(poolInfo);
    if (poolResult != vk::Result::eSuccess) {
        return CommandPoolResult::err(VulkanError::CommandPoolCreationError);
    }

    const vk::CommandBufferAllocateInfo buffersAllocInfo {
        .commandPool = pool,
        .level = vk::CommandBufferLevel::ePrimary,
        .commandBufferCount = allocationCount
    };
    auto [buffersResult, cBs] = device->getDevice().allocateCommandBuffers(buffersAllocInfo);
    if (buffersResult != vk::Result::eSuccess) {
        return CommandPoolResult::err(VulkanError::CommandBufferCreationError);
    }

    std::vector<std::shared_ptr<vk::raii::CommandBuffer>> commandBuffers;
    commandBuffers.reserve(allocationCount);
    for (auto& commandBuffer : cBs) {
        commandBuffers.emplace_back(std::make_shared<vk::raii::CommandBuffer>(std::move(commandBuffer)));
    }


    return CommandPoolResult::ok(std::make_unique<VulkanCommandPool>(
        VulkanCommandPool(std::move(weakDevice), std::move(pool),
            std::move(commandBuffers))));
}

std::optional<VulkanError> VulkanCommandPool::allocate() {
    const auto device = weakDevice.lock();
    if (!device) return VulkanError::UnhandledException;

    const vk::CommandBufferAllocateInfo buffersAllocInfo {
        .commandPool = commandPool,
        .level = vk::CommandBufferLevel::ePrimary,
        .commandBufferCount = allocationCount
    };
    auto [buffersResult, cBs] = device->getDevice().allocateCommandBuffers(buffersAllocInfo);
    if (buffersResult != vk::Result::eSuccess) {
        return VulkanError::CommandBufferCreationError;
    }

    commandBuffers.reserve(commandBuffers.size() + allocationCount);
    // const uint32_t oldSize = commandBuffers.size();
    for (auto& commandBuffer: cBs) {
        commandBuffers.push_back(std::make_unique<vk::raii::CommandBuffer>(std::move(commandBuffer)));
    }

    return std::nullopt; // no error
}

std::optional<VulkanError> VulkanCommandPool::reset() const {
    const auto device = weakDevice.lock();
    if (!device) return VulkanError::UnhandledException;

    const auto result = commandPool.reset();
    if (result != vk::Result::eSuccess) {
        return VulkanError::FailedToResetCommandPool;
    }
    return std::nullopt;
}

std::optional<VulkanError> VulkanCommandBuffer::begin() {
    if (began || beganPass) return std::nullopt;
    if (commandBuffer->begin({}) != vk::Result::eSuccess) {
        return VulkanError::FailedToBeginCommandBuffer;
    }
    began = true;
    return std::nullopt;
}

void VulkanCommandBuffer::transformImage(const vk::Image image, const vk::ImageLayout beginLayout,
        const vk::ImageLayout endLayout) const {
    const vk::ImageMemoryBarrier2 barrier{
        .srcStageMask = vk::PipelineStageFlagBits2::eColorAttachmentOutput,
        .srcAccessMask = {},
        .dstStageMask = vk::PipelineStageFlagBits2::eColorAttachmentOutput,
        .dstAccessMask = vk::AccessFlagBits2::eColorAttachmentWrite,
        .oldLayout = beginLayout,
        .newLayout = endLayout,
        .image = image,
        .subresourceRange = vk::ImageSubresourceRange{
            .aspectMask = vk::ImageAspectFlagBits::eColor,
            .baseMipLevel = 0,
            .levelCount = 1,
            .baseArrayLayer = 0,
            .layerCount = 1
        }
    };
    const vk::DependencyInfo dependencyInfo{
        .dependencyFlags = {},
        .imageMemoryBarrierCount = 1,
        .pImageMemoryBarriers = &barrier
    };
    commandBuffer->pipelineBarrier2(dependencyInfo);
}

std::optional<VulkanError> VulkanCommandBuffer::transformTexture(const VulkanTexture &texture,
                                                                 const TextureUses beginUses, const TextureUses endUses) const {
    transformImage(texture.image, VulkanConversion::mapTextureUses(beginUses),
        VulkanConversion::mapTextureUses(endUses));
    return std::nullopt;
}

std::optional<VulkanError> VulkanCommandBuffer::transformSurface(const VulkanSurface &surface,
    const TextureUses beginUse) const {
    const auto texture = surface.images[surface.imageIndex];
    transformImage(texture, VulkanConversion::mapTextureUses(beginUse),
        vk::ImageLayout::ePresentSrcKHR);
    return std::nullopt;
}

std::optional<VulkanError> VulkanCommandBuffer::transformBuffer(const VulkanBuffer &buffer, BufferUses beginUses,
                                                                BufferUses endUses) {
    return std::nullopt;
}

std::optional<VulkanError> VulkanCommandBuffer::beginRenderPass(
        const std::vector<RenderAttachment<VulkanApi>> &renderAttachments) const {
    if (beganPass || renderAttachments.empty()) return std::nullopt;
    std::vector<vk::RenderingAttachmentInfo> attachments;
    const vk::RenderingInfo info = VulkanConversion::mapRenderAttachments(renderAttachments, attachments);
    commandBuffer->beginRendering(info);
    commandBuffer->setViewport(0, vk::Viewport{
        0.0f, 0.0f, static_cast<float>(renderAttachments[0].size.width),
        static_cast<float>(renderAttachments[0].size.height), 0.0f, 1.0f
    });
    commandBuffer->setScissor(0, vk::Rect2D{vk::Offset2D(0, 0),
        VulkanConversion::mapExtent2D(renderAttachments[0].size)});
    return std::nullopt;
}

std::optional<VulkanError> VulkanCommandBuffer::draw(const uint32_t vertexCount, const uint32_t instanceCount,
        const uint32_t firstVertex, const uint32_t firstInstance) const {
    commandBuffer->draw(vertexCount, instanceCount, firstVertex, firstInstance);
    return std::nullopt;
}

std::optional<VulkanError> VulkanCommandBuffer::setPipeline(const VulkanRenderPipeline &renderPipeline) const {
    commandBuffer->bindPipeline(vk::PipelineBindPoint::eGraphics, renderPipeline.pipeline);
    return std::nullopt;
}

std::optional<VulkanError> VulkanCommandBuffer::endRenderPass() const {
    commandBuffer->endRendering();
    return std::nullopt;
}

std::optional<VulkanError> VulkanCommandBuffer::end() {
    if (!began || beganPass || commandBuffer->end() != vk::Result::eSuccess) {
        return VulkanError::FailedToEndCommandBuffer;
    }
    began = false;
    return std::nullopt;
}

VulkanCommandBuffer::~VulkanCommandBuffer() {
    if (const auto device = weakDevice.lock()) {
        device->releaseCommandBuffer(handle);
    }
}

}
