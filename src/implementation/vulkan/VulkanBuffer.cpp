//
// Created by Nemesis Verstraete on 16/10/2026.
//

#include "VulkanBuffer.h"
#include "VulkanDevice.h"

namespace rhi::vulkan {

VulkanBuffer::VulkanBuffer(std::shared_ptr<VulkanDevice> device,
    std::function<void(uint32_t, uint32_t, uint32_t)> destructCallback, const MemoryAllocation& allocation)
    : destructCallback(std::move(destructCallback)), device(std::move(device)),
      poolIdx(allocation.poolIndex), nodeIdx(allocation.nodeIndex), memoryType(allocation.memoryType) {}

VulkanBuffer::~VulkanBuffer() {
    if (destructCallback) {
        destructCallback(poolIdx, nodeIdx, memoryType);
    }
}

}