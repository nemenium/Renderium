//
// Created by Nemesis Verstraete on 02/10/2026.
//

#pragma once
#include <algorithm>
#include <optional>

#include "Texture.h"
#include "DeviceErrorState.h"
#include "DeviceImpl.h"
#include "ITexture.h"
#include "DeviceState.h"
#include "../track/ResourceUses.h"

namespace rhi {

template<typename Api>
class SurfaceImpl;
template<typename Api>
class CommandTranslation;

template<typename Api>
class TextureViewImpl : public renderium::TextureView::Impl {
public:
    using TextureView = Api::TextureView;
private:
    explicit TextureViewImpl(TextureView textureView) : textureView(std::move(textureView)) {}
    TextureView textureView;

    friend class TextureImpl<Api>;
    friend class CommandTranslation<Api>;
};

template<typename Api>
class TextureResource final : public renderium::detail::TextureResource {
public:
    TextureResource(std::shared_ptr<DeviceState<Api>> deviceState, const resource::ResourceId id,
        const renderium::TextureDescriptor& descriptor)
        : renderium::detail::TextureResource(descriptor.size.width,
                                             descriptor.size.height, descriptor.size.depthOrArrayLayers,
                                             descriptor.mipLevelCount, descriptor.sampleCount, descriptor.dimension,
                                             descriptor.format, descriptor.usage), id(id),
                                             deviceState(std::move(deviceState)) {}

    ~TextureResource() override {
        deviceState->textures.removeRef(id.handle, id.version);
        deviceState->textureTracker.remove(id);
    }

    std::unique_ptr<renderium::TextureView::Impl>
        createView(const renderium::TextureViewDescriptor &descriptor) override;

    [[nodiscard]] DeviceState<Api>& getDeviceState() const { return *deviceState; }
    [[nodiscard]] resource::ResourceId getId() const { return id; }
private:
    resource::ResourceId id;
    std::shared_ptr<DeviceState<Api>> deviceState;
};

bool validateTextureDescriptor(Process& process, const renderium::TextureDescriptor& descriptor);

template<typename Api>
class TextureImpl : public ITexture {
public:
    using Texture = Api::Texture;
    using Surface = Api::Surface;

    std::unique_ptr<renderium::TextureView::Impl> createView(const renderium::TextureViewDescriptor &descriptor) override;
private:
    explicit TextureImpl(Texture texture, std::weak_ptr<DeviceState<Api>> weakDeviceState,
        std::shared_ptr<Surface> surface = nullptr) : texture(std::move(texture)),
        weakDeviceState(std::move(weakDeviceState)), surface(std::move(surface)) {}
    Texture texture;
    std::weak_ptr<DeviceState<Api>> weakDeviceState;
    std::shared_ptr<Surface> surface = nullptr;

    friend class DeviceImpl<Api>;
    friend class SurfaceImpl<Api>;
    friend class CommandTranslation<Api>;
};

}
