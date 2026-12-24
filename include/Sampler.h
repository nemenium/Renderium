//
// Created by Nemesis Verstraete on 06/08/2026.
//

#pragma once
#include <memory>

namespace renderium {

enum class AddressMode {
    ClampToEdge,
    Repeat,
    MirrorRepeat
};

enum class FilterMode {
    Nearest, // MINECRAFT
    Linear
};

enum class CompareFunction {
    Never,
    Less,
    Equal,
    LessEqual,
    Greater,
    NotEqual,
    GreaterEqual,
    Always
};

enum class MipmapFilterMode {
    Nearest,
    Linear
};

struct SamplerDescriptor {
    AddressMode addressModeU = AddressMode::ClampToEdge;
    AddressMode addressModeV = AddressMode::ClampToEdge;
    AddressMode addressModeW = AddressMode::ClampToEdge;
    FilterMode magFilter = FilterMode::Nearest;
    FilterMode minFilter = FilterMode::Nearest;
    MipmapFilterMode mipmapFilter = MipmapFilterMode::Nearest;
    float lodMinClamp = 0;
    float lodMaxClamp = 32;
    CompareFunction compare;
    uint16_t maxAnisotropy = 1;
};

class Sampler {
public:
private:
    explicit Sampler(std::shared_ptr<detail::Resource> resource) : resource(std::move(resource)) {}
    std::shared_ptr<detail::Resource> resource;

    friend class Device;
};

}