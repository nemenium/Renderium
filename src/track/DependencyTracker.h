//
// Created by Nemesis Verstraete on 14/12/2026.
//

#pragma once
#include "../implementation/CommandEncoderImpl.h"
#include "../implementation/DeviceState.h"
#include "../resource/ResourceTracker.h"


namespace rhi {

template<typename Api>
class DependencyTracker {
public:
    explicit DependencyTracker(std::weak_ptr<DeviceState<Api>> deviceState)
        : weakDeviceState(std::move(deviceState)) {}

    void addDependenciesFromCommandCollection(const CommandCollection& collection, std::uint32_t currentTimelineIndex);
    void addRenderPipelineDependency(resource::ResourceId id, std::uint32_t currentTimelineIndex);

    void updateDependencies(std::uint32_t currentTimelineIndex);
private:
    std::weak_ptr<DeviceState<Api>> weakDeviceState;

    resource::ResourceTracker bufferTracker;
    resource::ResourceTracker textureTracker;
    resource::ResourceTracker renderPipelineTracker;
};

}
