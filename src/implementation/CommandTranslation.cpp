//
// Created by Nemesis Verstraete on 14/11/2026.
//

#include "CommandTranslation.h"

#include <print>
#include <ranges>

#include "API.h"
#include "PassImpl.h"
#include "PipelineImpl.h"
#include "vulkan/VulkanCommandBuffer.h"
#include "vulkan/VulkanTexture.h"
#include "SurfaceImpl.h"
#include "../utils/Multimap.h"

#include "vulkan/VulkanPipeline.h"

namespace rhi {

template<typename Api>
void CommandTranslation<Api>::translateCommands(CommandBufferImpl<Api> &commandBuffer) {
    auto process = Process(commandBuffer.deviceState->errorState);
    auto& commands = commandBuffer.collection.commands;

    begin(*commandBuffer.commandBuffer, process);

    for (const auto& commandPair : commands.entries) {
        if (process.caughtError()) {
            break;
        }
        switch (commandPair.first) {
            // transformations
            case CommandUnitType::TextureTransformation: {
                const auto* transformation = commands.data.template getObject<const Transformation<TextureUses>>(commandPair.second);
                if (!transformation) {
                    process.report(TranslationError);
                    break;
                }
                transformTexture(commandBuffer, *transformation, process);
                break;
            }
            case CommandUnitType::BufferTransformation: {
                break;
            }

            // render pass
            case CommandUnitType::ComputePass: {
                break;
            }
            case CommandUnitType::RenderPass: {
                const auto* pass = commands.data.template
                    getObject<const PassCommand<PassType::Render, Api>>(commandPair.second);
                if (!pass) {
                    process.report(TranslationError);
                    break;
                }
                translateRenderPass(commandBuffer, *pass->pass, process);
                break;
            }
            default: break; // gift for compiler
        }
    }

    auto surfaces = surfacesFromCommandCollection(commandBuffer.collection, *commandBuffer.deviceState);
    for (auto* surface : surfaces) {
        transformSurface(*commandBuffer.commandBuffer, *surface, TextureUses::RenderTarget, process);
    }

    end(*commandBuffer.commandBuffer, process);
}

template<typename Api>
std::vector<typename Api::Surface*> CommandTranslation<Api>::surfacesFromCommandCollection(
        const CommandCollection &collection, DeviceState<Api>& deviceState) {

    std::vector<typename Api::Surface*> usedSurfaces;
    const auto&[entries, data]= collection.commands;
    for (const auto&[type, index] : entries) {
        if (type != CommandUnitType::RenderPass) continue;

        const auto* pass = data.getObject<const PassCommand<PassType::Render, Api>>(index);
        if (!pass) continue;

        for (const auto& attachment : pass->pass->renderAttachments) { // vec empty error
            auto& textureResource = static_cast<TextureResource<Api>&>(*attachment.textureView.textureResource);
            auto* texturePtr = deviceState.textures.get(textureResource.getId());
            if (!texturePtr) continue;
            auto& texture = static_cast<TextureImpl<Api>&>(*texturePtr);
            if (!texture.surface) continue; // The texture doesn't come from a surface.

            usedSurfaces.push_back(&*texture.surface);
        }
    }

    return std::move(usedSurfaces);
}

template<typename Api>
void CommandTranslation<Api>::begin(CommandBuffer &commandBuffer, Process &process) {
    auto result = commandBuffer.begin();
    if (result.has_value()) {
        process.report(Api::toError(*result));
    }
}

template<typename Api>
void CommandTranslation<Api>::transformTexture(CommandBufferImpl<Api>& commandBuffer,
    const Transformation<TextureUses> &transformation, Process &process) {
    auto* texture = commandBuffer.deviceState->textures.get(transformation.id);
    if (!texture) {
        process.report(TranslationError);
        return;
    }
    auto result = commandBuffer.commandBuffer->transformTexture(
        static_cast<TextureImpl<Api>*>(texture)->texture, transformation.beginUses, transformation.endUses);
    if (result.has_value()) {
        process.report(Api::toError(*result));
    }
}

template<typename Api>
void CommandTranslation<Api>::transformSurface(CommandBuffer &commandBuffer, Surface &surface, TextureUses beginUsage,
        Process& process) {
    auto result = commandBuffer.transformSurface(surface, beginUsage);
    if (result.has_value()) {
        process.report(Api::toError(*result));
    }
}

template<typename Api>
void CommandTranslation<Api>::beginRenderPass(CommandBuffer &commandBuffer, const PassImpl<PassType::Render, Api> &pass,
    Process &process) {
    std::vector<RenderAttachment<Api>> renderAttachments;
    renderAttachments.reserve(pass.renderAttachments.size());

    for (const auto& att : pass.renderAttachments) {
        if (!att.textureView.impl || !att.textureView.textureResource) continue; // bad texture view
        auto& textureView =
            static_cast<TextureViewImpl<Api>&>(*att.textureView.impl).textureView;
        const auto& id = static_cast<TextureResource<Api>*>(&*att.textureView.textureResource)->getId();

        auto it = pass.textureScope.getChanges().find(id);
        if (it == pass.textureScope.getChanges().end()) {
            process.report(TranslationError);
            continue;
        }

        auto& tex = att.textureView.textureResource;
        renderAttachments.emplace_back(textureView, it->second.end, att.loadOp, att.storeOp, att.clearValue,
            renderium::Extent3D{tex->width, tex->height, tex->depthOrArrayLayers});
    }

    auto result = commandBuffer.beginRenderPass(renderAttachments);
    if (result.has_value()) {
        process.report(Api::toError(*result));
    }
}

template<typename Api>
void CommandTranslation<Api>::translateRenderPass(CommandBufferImpl<Api>& commandBuffer,
        const PassImpl<PassType::Render, Api>& pass, Process &process) {
    auto& commands = pass.commandQueue;
    auto& chmBuffer = *commandBuffer.commandBuffer;

    beginRenderPass(chmBuffer, pass, process);
    if (process.caughtError()) return;

    // get the pipeline resource
    auto* pipelineResource = commandBuffer.deviceState->renderPipelines.get(pass.currentPipeline->id);
    if (!pipelineResource) {
        process.report(TranslationError);
        return;
    }
    auto& pipeline = static_cast<RenderPipelineImpl<Api>*>(pipelineResource)->pipeline;

    auto result = chmBuffer.setPipeline(pipeline);
    if (result.has_value()) {
        process.report(TranslationError);
        return;
    }

    for (uint32_t i = 0; i < commands.entries.size(); i++) {
        auto& command = commands.entries[i];
        switch (command.first) {
            case CommandType::Draw: {
                const auto* drawCmd = commands.template getObject<const DrawCommand>(i);
                if (!drawCmd) {
                    process.report(TranslationError);
                    break;
                }
                auto result = chmBuffer.draw(drawCmd->vertexCount, drawCmd->instanceCount,
                    drawCmd->firstVertex, drawCmd->firstInstance);
                if (result.has_value()) {
                    process.report(Api::toError(*result));
                }
                break;
            }
            default: break; // gift for the compiler
        }
    }

    endRenderPass(chmBuffer, process);
}

template<typename Api>
void CommandTranslation<Api>::endRenderPass(CommandBuffer &commandBuffer, Process &process) {
    auto result = commandBuffer.endRenderPass();
    if (result.has_value()) {
        process.report(Api::toError(*result));
    }
}

template<typename Api>
void CommandTranslation<Api>::end(CommandBuffer &commandBuffer, Process &process) {
    auto result = commandBuffer.end();
    if (result.has_value()) {
        process.report(Api::toError(*result));
    }
}

template class CommandTranslation<VulkanApi>;

}