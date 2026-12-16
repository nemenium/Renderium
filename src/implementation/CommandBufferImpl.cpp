//
// Created by Nemesis Verstraete on 14/11/2026.
//

#include "CommandBufferImpl.h"

#include "API.h"
#include "vulkan/VulkanCommandBuffer.h"

namespace rhi {

template class CommandBufferImpl<VulkanApi>;

}