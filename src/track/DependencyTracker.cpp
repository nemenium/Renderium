//
// Created by Nemesis Verstraete on 14/12/2026.
//

#include "DependencyTracker.h"

#include "../implementation/API.h"
#include "../utils/Data.h"
#include "../implementation/CommandEncoderImpl.h"

namespace rhi {

template<typename Api>
void DependencyTracker<Api>::addDependenciesFromCommandCollection(const CommandCollection &collection,
        const std::uint32_t currentTimelineIndex) {
    for (const auto&[type, index] : collection.commands.entries) {
        switch (type) {
            case CommandUnitType::TextureTransformation: {
                const auto* transformation = collection.commands.data.
                    getObject<const Transformation<TextureUses>>(index);
                if (!transformation) {
                    break;
                }
                textureTracker.addDependency(transformation->id, currentTimelineIndex);
                break;
            }
            case CommandUnitType::BufferTransformation: {
                const auto* transformation = collection.commands.data.
                    getObject<const Transformation<BufferUses>>(index);
                if (!transformation) {
                    break;
                }
                bufferTracker.addDependency(transformation->id, currentTimelineIndex);
                break;
            }
            case CommandUnitType::RenderPass: {
                const auto* pass = collection.commands.data.
                    getObject<const PassCommand<PassType::Render, Api>>(index);
                if (!pass) {
                    break;
                }
                addRenderPipelineDependency(pass->pass->currentPipeline->id, currentTimelineIndex);
                break;
            }
            default: break;
        }
    }
}

template<typename Api>
void DependencyTracker<Api>::addRenderPipelineDependency(
        const resource::ResourceId id, const std::uint32_t currentTimelineIndex) {
    renderPipelineTracker.addDependency(id, currentTimelineIndex);
}

template<typename Api>
void DependencyTracker<Api>::updateDependencies(std::uint32_t currentTimelineIndex) {
    auto deviceState = weakDeviceState.lock();
    if (!deviceState) return;
    bufferTracker.removeDependencies(deviceState->buffers, currentTimelineIndex);
    textureTracker.removeDependencies(deviceState->textures, currentTimelineIndex);
    renderPipelineTracker.removeDependencies(deviceState->renderPipelines, currentTimelineIndex);
}

template class DependencyTracker<VulkanApi>;

}