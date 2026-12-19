//
// Created by Nemesis Verstraete on 09/11/2026.
//

#include "PassImpl.h"

#include "API.h"
#include "PipelineImpl.h"
#include "TextureImpl.h"

namespace rhi {

template<typename Api>
void PassImpl<PassType::Render, Api>::begin(const renderium::RenderPassDescriptor &descriptor) {
    auto deviceState = weakDeviceState.lock();
    if (!deviceState) return; // validation(device state is invalid)

    renderAttachments.reserve(descriptor.colorAttachments.size());
    for (auto& attachment : descriptor.colorAttachments) {
        if (!attachment.textureView.textureResource) continue; // validation(view was created with a dead texture)
        auto resource = static_cast<const TextureResource<Api>&>(*attachment.textureView.textureResource);
        if (&resource.getDeviceState() != &*deviceState) continue; // validation(devices don't match)

        const resource::ResourceId id = resource.getId();
        if (textureScope.hasUsage(id)) continue; // already has attachment

        auto uses = resource.getDeviceState().textureTracker.get(id);
        if (!uses.has_value()) continue; // Texture doesn't exist in the texture tracker

        textureScope.addUsage(id,*uses, TextureUses::RenderTarget);

        renderAttachments.push_back({
            attachment.textureView,
            attachment.clearValue,
            attachment.loadOp,
            attachment.storeOp
        });
    }
}

template<typename Api>
void PassImpl<PassType::Render, Api>::setPipeline(std::shared_ptr<renderium::detail::Resource> pipeline) {
    if (hasEnded || !pipeline || currentPipeline) return;
    auto device = weakDeviceState.lock();
    if (!device) return;
    currentPipeline = std::dynamic_pointer_cast<RenderPipelineResource<Api>>(pipeline);
}

template<typename Api>
void PassImpl<PassType::Render, Api>::draw(const uint32_t vertexCount, const uint32_t instanceCount,
        const uint32_t firstVertex, const uint32_t firstInstance) {
    if (hasEnded) return;
    commandQueue.emplaceObject<DrawCommand>(vertexCount, instanceCount, firstVertex, firstInstance);
}

template<typename Api>
void PassImpl<PassType::Render, Api>::end() {
    hasEnded = true;
}

template class PassImpl<PassType::Render, VulkanApi>;

}