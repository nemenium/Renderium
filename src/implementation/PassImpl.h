//
// Created by Nemesis Verstraete on 03/11/2026.
//

#pragma once
#include <queue>

#include "Pass.h"
#include "Texture.h"
#include "PipelineImpl.h"
#include "../track/ScopeTracker.h"
#include "../utils/Data.h"
#include "../utils/Multimap.h"
#include "BufferImpl.h"

namespace rhi {
// commands

enum class CommandType {
    Draw
};

struct DrawCommand {
    static constexpr auto Type = CommandType::Draw;
    uint32_t vertexCount = 0;
    uint32_t instanceCount = 1;
    uint32_t firstVertex = 0;
    uint32_t firstInstance = 0;
};

enum class PassType {
    Render,
    Compute
};

template<typename Command>
concept ValidCommand = requires
{
    {std::remove_cvref_t<Command>::Type} -> std::convertible_to<CommandType>;
};


// pass

struct IPassImpl {
    virtual ~IPassImpl() = default;
    PassType type;
    explicit IPassImpl(const PassType type) : type(type) {}

    virtual void setPipeline(std::shared_ptr<renderium::detail::Resource> pipeline) = 0;
    virtual void draw(uint32_t vertexCount, uint32_t instanceCount, uint32_t firstVertex,
        uint32_t firstInstance) = 0;

    virtual void end() = 0;
};

template<PassType Type, typename Api>
class PassImpl;

// render pass

template<typename Api>
class PassImpl<PassType::Render, Api> : public IPassImpl {
public:
    void begin(const renderium::RenderPassDescriptor& descriptor);
    void setPipeline(std::shared_ptr<renderium::detail::Resource> pipeline) override;
    void draw(uint32_t vertexCount, uint32_t instanceCount, uint32_t firstVertex, uint32_t firstInstance) override;
    void end() override;
private:
    explicit PassImpl(std::weak_ptr<DeviceState<Api>> weakDeviceState)
        : IPassImpl(PassType::Render), weakDeviceState(std::move(weakDeviceState)) {}

    // commands get stored here
    utils::DataMultimap<CommandType> commandQueue;

    // the pipeline of this pass
    std::shared_ptr<RenderPipelineResource<Api>> currentPipeline = nullptr;

    struct OwnedRenderPassColorAttachment {
        renderium::TextureView textureView;
        renderium::Color clearValue;
        renderium::LoadOp loadOp;
        renderium::StoreOp storeOp;
    };

    // used render attachments
    std::vector<OwnedRenderPassColorAttachment> renderAttachments;

    // Scopes of the buffer and texture
    track::ScopeTracker<TextureUses> textureScope;
    track::ScopeTracker<BufferUses> bufferScope;

    bool hasEnded = false;
    std::weak_ptr<DeviceState<Api>> weakDeviceState;

    friend class CommandEncoderImpl<Api>;
    friend class QueueImpl<Api>;
    friend class CommandTranslation<Api>;
    friend class DependencyTracker<Api>;
};

}