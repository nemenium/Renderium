//
// Created by Nemesis Verstraete on 06/11/2026.
//

#include "QueueImpl.h"

#include <ostream>

#include "API.h"
#include "CommandTranslation.h"
#include "PassImpl.h"
#include "vulkan/VulkanDevice.h"
#include "BufferImpl.h"
#include "IBuffer.h"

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

    auto process = Process(deviceState->errorState);
    for (const auto& userCommandBuffer : commandBuffers) {
        auto& commandBuffer = static_cast<CommandBufferImpl<Api>&>(*userCommandBuffer.get().impl);
        dependencyTracker.addDependenciesFromCommandCollection(commandBuffer.collection, currentTimelineIndex);

        CommandTranslation<Api>::translateCommands(commandBuffer);

        std::vector<typename Api::Surface*> usedSurfaces =
            CommandTranslation<Api>::surfacesFromCommandCollection(commandBuffer.collection, *deviceState);

        auto result = queue.submit(*commandBuffer.commandBuffer, usedSurfaces, currentTimelineIndex);
        if (result.has_value()) {
            process.report(Api::toError(*result));
            continue;
        }

        inFlightPasses.push_back({currentTimelineIndex, commandBuffer.collection.passes});
    }

    incrementTimeline();
}

template<typename Api>
void QueueImpl<Api>::writeBuffer(const renderium::detail::Resource &buffer, const uint64_t bufferOffset,
    const std::span<const std::byte> data, const uint64_t dataOffset, const uint64_t size) {
    const auto* bufferPtr = deviceState->buffers.get(
        static_cast<const BufferResource<Api>&>(buffer).getId());

    auto process = Process(deviceState->errorState);
    if (!bufferPtr) {
        process.report({
            renderium::ErrorFilter::Validation,
            "Failed to write to buffer because it is dead."
        });
        return;
    }
    auto result = queue.writeBuffer(static_cast<BufferImpl<Api>*>(bufferPtr)->buffer,
        bufferOffset, data, dataOffset, size);
}

template<typename Api>
void QueueImpl<Api>::writeTexture(const renderium::TexelCopyTextureInfo &destination, const std::span<const std::byte> data,
    const renderium::TexelCopyBufferLayout &dataLayout, const renderium::Extent3D &size) {
    Impl::writeTexture(destination, data, dataLayout, size);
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