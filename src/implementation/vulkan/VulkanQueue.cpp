//
// Created by Nemesis Verstraete on 30/08/2026.
//

#include "VulkanQueue.h"

#include "VulkanDevice.h"
#include "VulkanSurface.h"

namespace rhi::vulkan {

VulkanQueue::QueueResult VulkanQueue::create(const VulkanDevice &device) {
    return QueueResult::ok(VulkanQueue(device.getDevice().getQueue(device.getQueueFamilyIndex(), 0)));
}

std::optional<VulkanError> VulkanQueue::submit(const VulkanCommandBuffer &commandBuffer,
    const std::vector<VulkanSurface *> &surfaces) const {

    // The semaphores that we need to wait on, this is to prevent rendering to a swap chain that is currently being presented.
    std::vector<vk::Semaphore> waitPresentCompleteSemaphores;
    waitPresentCompleteSemaphores.reserve(surfaces.size());
    // The semaphores that we need to signal, so when we are ready rendering, the swap chain(s) can present the output.
    std::vector<vk::Semaphore> signalPresentCompleteSemaphores;
    signalPresentCompleteSemaphores.reserve(surfaces.size());

    for (auto* surface : surfaces) {
        const uint32_t previousImageIndex = ((surface->imageIndex - 1) + surface->images.size()) % surface->images.size();
        waitPresentCompleteSemaphores.push_back(*surface->presentCompleteSemaphores[previousImageIndex]);
        signalPresentCompleteSemaphores.push_back(*surface->presentCompleteSemaphores[surface->imageIndex]);
        surface->begin();
    }

    vk::PipelineStageFlags waitForPresentationFinishedStage(vk::PipelineStageFlagBits::eColorAttachmentOutput);
    const vk::SubmitInfo info {
        .waitSemaphoreCount = static_cast<uint32_t>(surfaces.size()),
        .pWaitSemaphores = waitPresentCompleteSemaphores.data(),
        .pWaitDstStageMask = &waitForPresentationFinishedStage,
        .commandBufferCount = 1,
        .pCommandBuffers = &*commandBuffer.getCommandBuffer(),
        .signalSemaphoreCount = static_cast<uint32_t>(surfaces.size()),
        .pSignalSemaphores = signalPresentCompleteSemaphores.data()
    };
    if (queue.submit(info) != vk::Result::eSuccess) {
        return VulkanError::QueueSubmissionFailed;
    }
    return std::nullopt;
}

VulkanQueue::VulkanQueue(vk::raii::Queue queue) :  queue(std::move(queue)) {}

}