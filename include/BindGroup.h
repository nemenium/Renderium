//
// Created by Nemesis Verstraete on 24/12/2026.
//

#pragma once

#include <any>
#include <optional>
#include <vector>

#include "Pipeline.h"
#include "Texture.h"
#include "Sampler.h"
#include "Buffer.h"

namespace renderium {

// --- bind group layout ---

// buffer

enum class BufferBindingType {
    Uniform,
    Storage,
    ReadOnlyStorage
};

struct BufferBindingLayout {
    BufferBindingType type = BufferBindingType::Uniform;
    bool hadDynamicOffset = false;
    uint64_t minBindingSize = 0;
};

// sampler

enum class SamplerBindingType {
    Filtering,
    NonFiltering,
    Comparison
};

struct SamplerBindingLayout {
    SamplerBindingType type = SamplerBindingType::Filtering;
};

// texture

enum class TextureSampleType {
    Float,
    UnfilterableFloat,
    Depth,
    Sint,
    Uint
};

struct TextureBindingLayout {
    TextureSampleType sampleType = TextureSampleType::Float;
    TextureViewDimension viewDimension = TextureViewDimension::D2;
    bool multisampled = false;
};

enum class StorageTextureAccess {
    WriteOnly,
    ReadOnly,
    ReadWrite
};

struct StorageTextureBindingLayout {
    StorageTextureAccess access = StorageTextureAccess::WriteOnly;
    TextureFormat format;
    TextureViewDimension viewDimension = TextureViewDimension::D2;
};

struct ExternalTextureBindingLayout {};

// general

struct BindGroupLayoutEntry {
    uint32_t binding{};
    ShaderStages visibility;

    std::optional<BufferBindingLayout> buffer;
    std::optional<SamplerBindingLayout> sampler;
    std::optional<TextureBindingLayout> texture;
    std::optional<StorageTextureBindingLayout> storageTexture;
    std::optional<ExternalTextureBindingLayout> externalTexture;
};

struct BindGroupLayoutDescriptor {
    std::vector<BindGroupLayoutEntry> entries;
};

class BindGroupLayout {

};

// --- bind group ---

using BindingResource = std::variant<
    Sampler,
    Texture,
    TextureView,
    Buffer
>;

struct BindGroupEntry {
    uint32_t binding;
    BindingResource resource;
};

struct BindGroupDescriptor {
    const BindGroupLayout& layout;
    std::vector<BindGroupEntry> entries;
};

class BindGroup {

};

// --- pipeline ---

struct PipelineLayoutDescriptor {
    std::vector<BindGroupLayout> bindGroupLayouts;
    uint32_t immediateSize = 0;
};

class PipelineLayout {

};

}