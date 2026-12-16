//
// Created by Nemesis Verstraete on 11/11/2026.
//

#include "CommandEncoderImpl.h"

#include "API.h"
#include "PassImpl.h"
#include "CommandBufferImpl.h"
#include "vulkan/VulkanCommandBuffer.h"
#include "../utils/Multimap.h"
#include "vulkan/VulkanCommandBuffer.h"

namespace rhi {

template<typename Api>
std::shared_ptr<IPassImpl> CommandEncoderImpl<Api>::beginRenderPass(
    const renderium::RenderPassDescriptor &descriptor) {
    if (hasFinished) return nullptr;
    auto pass = PassImpl<PassType::Render, Api>(deviceState);
    pass.begin(descriptor);
    passes.emplace(std::make_shared<PassImpl<PassType::Render, Api>>(std::move(pass)));
    return passes.back();
}

template<typename Api>
std::unique_ptr<renderium::CommandBuffer::Impl> CommandEncoderImpl<Api>::finish(
    const renderium::CommandBufferDescriptor &descriptor) {
    if (hasFinished) return nullptr;
    hasFinished = true;

    auto commandCollection = generateCommandCollection(); // queue is invalid after this

    return std::unique_ptr<renderium::CommandBuffer::Impl>(new CommandBufferImpl<Api>(
        std::move(deviceState), std::move(commandBuffer), std::move(commandCollection)));
}

template<typename Api>
CommandCollection CommandEncoderImpl<Api>::generateCommandCollection() {
    CommandCollection collection;

    while (!passes.empty()) {
        std::shared_ptr<IPassImpl> pass = std::move(passes.front());
        passes.pop();

        if (pass->type == PassType::Render) generateRenderPassCommands(collection, std::move(pass));
        // implement compute
    }

    return std::move(collection);
}

template<typename Api>
void CommandEncoderImpl<Api>::generateRenderPassCommands(CommandCollection &collection, std::shared_ptr<IPassImpl> pass) {
    const auto& renderPass = static_cast<const PassImpl<PassType::Render, Api>&>(*pass);
    insertChanges<BufferUses>(renderPass.bufferScope, collection);
    insertChanges<TextureUses>(renderPass.textureScope, collection);
    insertPass<PassType::Render>(std::move(pass), collection);
}

template<typename Api>
template<typename Use>
void CommandEncoderImpl<Api>::insertChanges(const track::ScopeTracker<Use> &tracker, CommandCollection &collection) {
    for (const auto& change : tracker.getChanges()) {
        if (change.second.begin == change.second.end) continue; // no changes were made
        collection.commands.emplaceObject<Transformation<Use>>(change.first, change.second.begin, change.second.end);
    }
}

template<typename Api>
template<PassType Type>
void CommandEncoderImpl<Api>::insertPass(std::shared_ptr<IPassImpl> pass, CommandCollection &collection) {
    if (!pass) return;
    collection.commands.emplaceObject<PassCommand<Type, Api>>(
        static_cast<PassImpl<Type, Api>*>(&*pass));
    collection.passes.emplace_back(std::move(pass));
}

template class CommandEncoderImpl<VulkanApi>;

}