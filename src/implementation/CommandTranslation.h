//
// Created by Nemesis Verstraete on 14/11/2026.
//

#pragma once
#include <cstdint>
#include <optional>

#include "CommandBufferImpl.h"

namespace renderium {
enum class RequestError;
}

namespace rhi {

template<typename Api>
struct RenderAttachment {
    Api::TextureView& view;
    TextureUses currentUse;
    renderium::LoadOp loadOp;
    renderium::StoreOp storOp;
    renderium::Color clearValue;
    renderium::Extent3D size;
};

template<typename Api>
class CommandTranslation {
public:
    static void translateCommands(CommandBufferImpl<Api>& commandBuffer);

    static std::vector<typename Api::Surface*> surfacesFromCommandCollection(const CommandCollection& collection, DeviceState<Api>& deviceState);
private:
    static inline const renderium::Error TranslationError = {
        renderium::ErrorFilter::Validation,
        "An unexpected error occurred while translating your commands to the native graphics api."
    };

    using CommandBuffer = Api::CommandBuffer;
    using Surface = Api::Surface;
    // translation commands
    static void begin(CommandBuffer& commandBuffer, Process& process);

    static void transformTexture(CommandBufferImpl<Api>& commandBuffer,
        const Transformation<TextureUses>& transformation, Process& process);
    static void transformSurface(CommandBuffer& commandBuffer, Surface& surface, TextureUses beginUsage,
        Process& process);
    // Transform it to a state where it can be presented.

    static void beginRenderPass(CommandBuffer& commandBuffer, const PassImpl<PassType::Render, Api>& pass, Process& process);

    static void translateRenderPass(CommandBufferImpl<Api>& commandBuffer,
        const PassImpl<PassType::Render, Api>& pass, Process& process);

    static void endRenderPass(CommandBuffer& commandBuffer, Process& process);

    static void end(CommandBuffer& commandBuffer, Process& process);
};


}
