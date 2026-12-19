//
// Created by Nemesis Verstraete on 30/08/2026.
//

#pragma once

#include <deque>

#include "CommandBufferImpl.h"
#include "../track/DependencyTracker.h"
#include "DeviceState.h"
#include "DeviceImpl.h"
#include "Queue.h"
#include "../resource/ResourceTracker.h"
#include "../synchronization/TimelineCounter.h"
#include "vulkan/VulkanQueue.h"

namespace rhi {

template<typename Api>
class QueueImpl : public renderium::Queue::Impl {
public:
    using Queue = Api::Queue;

    using QueueResult = renderium::Result<std::shared_ptr<QueueImpl>, renderium::RequestError>;
    static QueueResult create(std::shared_ptr<DeviceState<Api>> deviceState);

    void submit(const std::vector<std::reference_wrapper<const renderium::CommandBuffer>>& commandBuffers) override;
private:
    explicit QueueImpl(Queue queue, std::shared_ptr<DeviceState<Api>> deviceState)
        : queue(std::move(queue)), deviceState(std::move(deviceState)), dependencyTracker(this->deviceState) {}
    Queue queue;
    std::shared_ptr<DeviceState<Api>> deviceState;

    void incrementTimeline();
    synchronization::TimelineCounter submitTimeline;
    uint32_t devicePoll();
    synchronization::TimelineCounter completedTimeline;

    DependencyTracker<Api> dependencyTracker;

    // multi thread sync
    std::mutex lock;

    struct InFlightPasses {
        uint32_t timelineIndex;
        std::vector<std::shared_ptr<IPassImpl>> passes;
    };
    std::deque<InFlightPasses> inFlightPasses;
    friend class DeviceImpl<Api>;
    friend class SurfaceImpl<Api>;
};

}