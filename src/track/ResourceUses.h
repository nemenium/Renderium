//
// Created by Nemesis Verstraete on 14/12/2026.
//

#pragma once

namespace rhi {

enum class BufferUses {
    Undefined,
    CopySrc,
    CopyDst,
    Vertex,
    Index,
    Uniform,
    ShaderRead,
    StorageReadWrite,
    Indirect,
    AccelerationStructure
};

enum class TextureUses {
    Undefined,
    CopyDst,
    CopySrc,
    ShaderRead,
    StorageReadWrite,
    RenderTarget,
    DepthStencilWrite,
    DepthStencilRead,
    Present
};

}