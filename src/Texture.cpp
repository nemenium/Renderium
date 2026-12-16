//
// Created by Nemesis Verstraete on 05/11/2026.
//

#include <Texture.h>

#include "utils/BitwiseOperations.h"

namespace renderium {

TextureView Texture::createView(const TextureViewDescriptor &descriptor) const {
    if (!resource) return TextureView(nullptr, nullptr);

    TextureViewDescriptor desc = descriptor;
    if (descriptor.format == TextureFormat::None) {
        desc.format = resource->format;
    }
    if (descriptor.usage == TextureUsages::None ) {
        desc.usage = resource->usage;
    }
    return TextureView(resource->createView(desc), resource);
}

}