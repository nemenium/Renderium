//
// Created by Nemesis Verstraete on 30/08/2026.
//

#include "VulkanQueue.h"

#include <print>
#include <ranges>

#include "VulkanDevice.h"
#include "VulkanSurface.h"

namespace rhi::vulkan {

VulkanQueue::QueueResult VulkanQueue::create(VulkanDevice &device) {
    auto stagingResult = StagingManager::create(device.weak_from_this());
    if (!stagingResult.isOk()) {
        return QueueResult::err(stagingResult.unwrapError());
    }

    return QueueResult::ok(VulkanQueue(device.getDevice().getQueue(device.getQueueFamilyIndex(), 0),
        std::move(stagingResult.unwrap()) ,device.weak_from_this()));
}

std::optional<VulkanError> VulkanQueue::submit(const VulkanCommandBuffer &commandBuffer,
    const std::vector<VulkanSurface *> &surfaces, const uint32_t currentSubmitIndex) const {

    const auto device = weakDevice.lock();
    if (!device) {
        return VulkanError::UnhandledException;
    }

    // The semaphores that we need to wait on, this is to prevent rendering to a swap chain that is currently being presented.
    std::vector<vk::Semaphore> waitSemaphores;
    std::vector<uint64_t> waitValues;
    waitSemaphores.reserve(surfaces.size() + 1);

    // The semaphores that we need to signal, so when we are ready rendering, the swap chain(s) can present the output.
    std::vector<vk::Semaphore> signalSemaphores;
    std::vector<uint64_t> signalValues;
    signalSemaphores.reserve(surfaces.size() + 1);

    // The stage inside the pipeline where the waiting needs to be done.
    std::vector<vk::PipelineStageFlags> waitStages;
    waitValues.reserve(surfaces.size() + 1);

    // Initialization for the one timeline index of the device
    waitSemaphores.push_back(*device->getTimelineSemaphore().getSemaphore());
    waitValues.push_back(currentSubmitIndex);
    waitStages.emplace_back(vk::PipelineStageFlagBits::eColorAttachmentOutput);

    signalSemaphores.push_back(*device->getTimelineSemaphore().getSemaphore());
    signalValues.push_back(currentSubmitIndex + 1);

    for (auto* surface : surfaces) {
        waitSemaphores.push_back(*surface->presentCompleteSemaphores[surface->frameIndex]);
        waitValues.push_back(0);
        waitStages.emplace_back(vk::PipelineStageFlagBits::eColorAttachmentOutput);

        signalSemaphores.push_back(*surface->renderFinishedSemaphores[surface->imageIndex]);
        signalValues.push_back(0);
    }

    vk::TimelineSemaphoreSubmitInfo timelineInfo{
        .waitSemaphoreValueCount = static_cast<uint32_t>(waitValues.size()),
        .pWaitSemaphoreValues = waitValues.data(),
        .signalSemaphoreValueCount = static_cast<uint32_t>(signalValues.size()),
        .pSignalSemaphoreValues = signalValues.data(),
    };

    const vk::SubmitInfo info {
        .pNext = &timelineInfo,
        .waitSemaphoreCount = static_cast<uint32_t>(waitSemaphores.size()),
        .pWaitSemaphores = waitSemaphores.data(),
        .pWaitDstStageMask = waitStages.data(),
        .commandBufferCount = 1,
        .pCommandBuffers = &*commandBuffer.getCommandBuffer(),
        .signalSemaphoreCount = static_cast<uint32_t>(signalSemaphores.size()),
        .pSignalSemaphores = signalSemaphores.data()
    };
    if (queue.submit(info) != vk::Result::eSuccess) {
        return VulkanError::QueueSubmissionFailed;
    }
    return std::nullopt;
}

VulkanQueue::StagingManager::Result VulkanQueue::StagingManager::create(std::weak_ptr<VulkanDevice> weakDevice) {
    const auto device = weakDevice.lock();
    if (!device) return Result::err(VulkanError::UnhandledException);

    std::vector<StagingBuffer> buffers;
    buffers.reserve(defaultAllocCount);
    for (uint32_t _ : std::views::iota(uint32_t{0}, defaultAllocCount)) {
        auto result = createStagingBuffer(*device);
        if (!result.isOk()) continue;
        buffers.push_back(std::move(result.unwrap()));
    }

    return Result::ok(StagingManager(std::move(weakDevice), std::move(buffers)));
}

std::optional<VulkanError> VulkanQueue::StagingManager::writeBuffer(const VulkanBuffer &buffer, uint64_t bufferOffset,
    std::span<const std::byte> data, uint64_t dataOffset, uint64_t size) {

}

std::optional<VulkanError> VulkanQueue::StagingManager::writeTexture(
    const TexelCopyTextureInfoImpl<VulkanApi> &destination, std::span<const std::byte> data,
    const renderium::TexelCopyBufferLayout &dataLayout, const renderium::Extent3D &size) {
}

uint32_t VulkanQueue::StagingManager::requiredStagingBufferCount(const uint64_t size) {
    return static_cast<uint32_t>((size + allocSize - 1) >> allocShift);
}

VulkanQueue::StagingManager::BufferResult VulkanQueue::StagingManager::createStagingBuffer(const VulkanDevice &device) {
    // create buffer
    auto queueFamilyIndex = device.getQueueFamilyIndex();
    const vk::BufferCreateInfo bufferInfo{
        .size = allocSize,
        .usage = stagingUsages,
        .sharingMode = vk::SharingMode::eExclusive,
        .queueFamilyIndexCount = 1,
        .pQueueFamilyIndices = &queueFamilyIndex
    };

    auto [bufferResult, buffer] = device.device->createBuffer(bufferInfo);
    if (bufferResult != vk::Result::eSuccess) {
        return BufferResult::err(VulkanError::StagingBufferCreationFailed);
    }

    // find memory type for the buffer
    auto memoryType = VulkanDevice::findMemoryType(
        device.getPhysicalDevice(), buffer.getMemoryRequirements().memoryTypeBits, memoryProperties);
    if (!memoryType.has_value()) {
        return BufferResult::err(VulkanError::NoCompatibleMemoryTypeFound);
    }

    // allocate memory
    const vk::MemoryAllocateInfo memoryInfo {
        .allocationSize = allocSize,
        .memoryTypeIndex = *memoryType,
    };
    auto [memoryResult, memory] = device.device->allocateMemory(memoryInfo);
    if (memoryResult != vk::Result::eSuccess) {
        return BufferResult::err(VulkanError::OutOfHostMemory);
    }

    // assign the memory to the buffer
    if (buffer.bindMemory(memory, 0) != vk::Result::eSuccess) {
        return BufferResult::err(VulkanError::BufferBindingToMemoryFailed);
    }

    const vk::MemoryMapInfo mapInfo{
        .memory = memory,
        .offset = 0,
        .size = allocSize,
    };
    auto mapResult = device.device->mapMemory2(mapInfo);
    if (!mapResult.has_value()) {
        return BufferResult::err(VulkanError::MappingBufferFailed);
    }

    return BufferResult::ok({std::move(memory), std::move(buffer),
        mapResult.value, 0});
}

}