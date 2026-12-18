//
// Created by Nemesis Verstraete on 02/11/2026.
//

#pragma once
#include <optional>
#include <memory>

#include "CommandEncoder.h"
#include "DeviceState.h"
#include "TextureImpl.h"
#include "../utils/Multimap.h"
#include "PassImpl.h"

namespace rhi {

enum class CommandUnitType {
    TextureTransformation,
    BufferTransformation,
    RenderPass,
    ComputePass
};

// Every command needs to have a static constexpr Type so it can be linked to its command type

template<track::Use Use>
struct Transformation {
    static constexpr auto Type = std::is_same_v<Use, BufferUses> ?
        CommandUnitType::BufferTransformation : CommandUnitType::TextureTransformation;
    resource::ResourceId id;
    Use beginUses;
    Use endUses;
};

template<PassType PType, typename Api>
struct PassCommand {
    static constexpr auto Type = PType == PassType::Render ?
        CommandUnitType::RenderPass : CommandUnitType::ComputePass;
    const PassImpl<PType, Api>* pass;
};

template<utils::EnumType Enum>
using CommandCollectionEntry = std::pair<Enum, uint32_t>;

struct CommandCollection {
    utils::DataMultimap<CommandUnitType> commands;
    std::vector<std::shared_ptr<IPassImpl>> passes; // keeps them alive via RAII
};

template<typename Api>
class CommandEncoderImpl : public renderium::CommandEncoder::Impl {
public:
    using Device = Api::Device;
    using CommandBuffer = Api::CommandBuffer;

    std::shared_ptr<IPassImpl>
        beginRenderPass(const renderium::RenderPassDescriptor &descriptor) override;
    std::unique_ptr<renderium::CommandBuffer::Impl>
        finish(const renderium::CommandBufferDescriptor &descriptor) override;
private:
    explicit CommandEncoderImpl(std::shared_ptr<DeviceState<Api>> device, std::unique_ptr<CommandBuffer> commandBuffer)
        : deviceState(std::move(device)), commandBuffer(std::move(commandBuffer)) {}

    CommandCollection generateCommandCollection();
    void generateRenderPassCommands(CommandCollection& collection, std::shared_ptr<IPassImpl> pass);

    // helper
    template<typename Use>
    void insertChanges(const track::ScopeTracker<Use>& tracker, CommandCollection& collection);
    template<PassType Type>
    void insertPass(std::shared_ptr<IPassImpl> pass, CommandCollection& collection);

    std::shared_ptr<DeviceState<Api>> deviceState;

    // its specific members
    std::unique_ptr<CommandBuffer> commandBuffer;
    std::queue<std::shared_ptr<IPassImpl>> passes;

    // prevent double finish
    bool hasFinished = false;

    friend class DeviceImpl<Api>;
};

}
