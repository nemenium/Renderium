//
// Created by Nemesis Verstraete on 06/11/2026.
//

#include "QueueImpl.h"

#include <ostream>

#include "API.h"
#include "CommandTranslation.h"
#include "PassImpl.h"
#include "vulkan/VulkanDevice.h"

#include <thread>
#include <chrono>
#include <print>

namespace rhi {

template<typename Api>
QueueImpl<Api>::QueueResult QueueImpl<Api>::create(std::shared_ptr<DeviceState<Api>> deviceState) {
    auto result = Api::Queue::create(*deviceState->device);
    if (!result.isOk()) {
        return QueueResult::err(renderium::RequestError::QueueCreateError);
    }
    return QueueResult::ok(std::shared_ptr<QueueImpl>(
        new QueueImpl(std::move(result.unwrap()), std::move(deviceState)) ));
}

template<typename Api>
void QueueImpl<Api>::submit(const std::vector<std::reference_wrapper<const renderium::CommandBuffer>>& commandBuffers) {
    std::lock_guard guard(lock);

    completedTimeline.set(devicePoll());
    while (!inFlightPasses.empty() &&
        inFlightPasses.front().timelineIndex < completedTimeline.get()) {
        inFlightPasses.pop_front();
    }
    dependencyTracker.updateDependencies(completedTimeline.get());

    auto currentGPUTimelineIndex = devicePoll();
    auto currentTimelineIndex = submitTimeline.get();

    while ((currentTimelineIndex - currentGPUTimelineIndex) > 3) {
        std::this_thread::yield();
        currentGPUTimelineIndex = devicePoll();
    }

    for (const auto& userCommandBuffer : commandBuffers) {
        auto& commandBuffer = static_cast<CommandBufferImpl<Api>&>(*userCommandBuffer.get().impl);
        dependencyTracker.addDependenciesFromCommandCollection(commandBuffer.collection, currentTimelineIndex);

        CommandTranslation<Api>::translateCommands(commandBuffer);

        std::vector<typename Api::Surface*> usedSurfaces =
            CommandTranslation<Api>::surfacesFromCommandCollection(commandBuffer.collection, *deviceState);

        queue.submit(*commandBuffer.commandBuffer, *deviceState->device, usedSurfaces, currentTimelineIndex);
        inFlightPasses.push_back({currentTimelineIndex, commandBuffer.collection.passes});
    }

    incrementTimeline();
}

template<typename Api>
void QueueImpl<Api>::incrementTimeline() {
    submitTimeline.increase();
    dependencyTracker.updateDependencies(completedTimeline.get());
}

template<typename Api>
uint32_t QueueImpl<Api>::devicePoll() {
    auto pollingResult = deviceState->device->poll(); // Polls current completed timeline index.
    auto process = Process(deviceState->errorState);
    if (!pollingResult.isOk()) {
        process.report(Api::toError(pollingResult.unwrapError()));
        return 0;
    }
    return pollingResult.unwrap();
}

template class QueueImpl<VulkanApi>;

}