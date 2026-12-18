//
// Created by Nemesis Verstraete on 30/08/2026.
//

#include "VulkanQueue.h"

#include <print>

#include "VulkanDevice.h"
#include "VulkanSurface.h"

namespace rhi::vulkan {

VulkanQueue::QueueResult VulkanQueue::create(const VulkanDevice &device) {
    return QueueResult::ok(VulkanQueue(device.getDevice().getQueue(device.getQueueFamilyIndex(), 0)));
}

std::optional<VulkanError> VulkanQueue::submit(const VulkanCommandBuffer &commandBuffer, const VulkanDevice &device,
    const std::vector<VulkanSurface *> &surfaces, uint32_t currentSubmitIndex) const {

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
    waitSemaphores.push_back(*device.getTimelineSemaphore().getSemaphore());
    waitValues.push_back(currentSubmitIndex);
    waitStages.emplace_back(vk::PipelineStageFlagBits::eColorAttachmentOutput);

    signalSemaphores.push_back(*device.getTimelineSemaphore().getSemaphore());
    signalValues.push_back(currentSubmitIndex + 1);

    for (auto* surface : surfaces) {
        std::println("HIIIIIIIIIIIIIIIIIIIIIIIII");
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

VulkanQueue::VulkanQueue(vk::raii::Queue queue) :  queue(std::move(queue)) {}

}