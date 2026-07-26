/*
 * This file is part of the Vulkan Rendering Engine.
 *
 * Developed for Animalliketree's game engine.
 * 
 * This program uses the MIT license; see the LICENSE file at the root
 * directory of this repository for more details.
 */

#include <cassert>

#include <cstdint>
#include <vector>
#include <volk.h>

#include "../../src/graphics/vulkan_renderer.hpp"
#include "../../src/utils/log.hpp"
#include "vk_fn.hpp"
#include "vk_swapchain.hpp"

namespace graphics {
VulkanResult<utils::None>
VulkanRenderer::create_descriptor_sets() noexcept {
#ifdef _DEBUG
    logger_.log(utils::Logger::Rank::Debug, "Called VulkanRenderer::create_descriptor_sets()");
#endif
    assert(descriptor_pool_ != nullptr);
    assert(uniform_buffers_.size() == SwapchainManager::kMaxFramesInFlight);

    std::vector<VkDescriptorSetLayout> layouts(
        SwapchainManager::kMaxFramesInFlight,
        descriptor_set_layout_
    );
    descriptor_sets_.resize(SwapchainManager::kMaxFramesInFlight);

    allocate_descriptor_sets(
        context_.device(),
        descriptor_pool_,
        SwapchainManager::kMaxFramesInFlight,
        layouts.data(),
        descriptor_sets_.data()
    ).expect("Should have allocated descriptor sets");

    for (uint32_t i = 0; i < SwapchainManager::kMaxFramesInFlight; i++) {
        const VkDescriptorBufferInfo buf_info{
            .buffer = uniform_buffers_[i].buffer,
            .offset = 0,
            .range  = VK_WHOLE_SIZE,
        };
        const VkWriteDescriptorSet write_info{
            .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
            .pNext            = nullptr,
            .dstSet           = descriptor_sets_[i],
            .dstBinding       = 0,
            .dstArrayElement  = 0,
            .descriptorCount  = 1,
            .descriptorType   = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
            .pImageInfo       = nullptr,
            .pBufferInfo      = &buf_info,
            .pTexelBufferView = nullptr,
        };

        vkUpdateDescriptorSets(context_.device(), 1, &write_info, 0, nullptr);
    }

    return utils::Ok<utils::None>();
}

void
VulkanRenderer::create_uniform_buffers() noexcept {
#ifdef _DEBUG
    logger_.log(utils::Logger::Rank::Debug, "Called VulkanRenderer::create_uniform_buffers()");
#endif
    assert(uniform_buffers_.empty() && uniform_buffer_maps_.empty());

    constexpr VkDeviceSize buf_size = sizeof(ShaderData);

    uniform_buffers_.resize(    SwapchainManager::kMaxFramesInFlight);
    uniform_buffer_maps_.resize(SwapchainManager::kMaxFramesInFlight);

    for (uint32_t i = 0; i < uniform_buffer_maps_.size(); i++) {
        void* data = nullptr;

        BufferHandle buf = create_buffer(
            context_.physical_device(),
            context_.device(),
            buf_size,
            VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
            VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT
        ).expect("Should have created a buffer");

        uniform_buffers_[i] = std::move(buf);

        VkResult r = vkMapMemory(
            context_.device(),
            uniform_buffers_[i].memory,
            uniform_buffers_[i].offset,
            buf_size,
            0,
            &data
        );
        if (r != VK_SUCCESS) {
            printf("Failed to map memory: %i\n", r);
            std::exit((int)utils::ExitCode::ErrorUnknown);
        }

        uniform_buffer_maps_[i] = std::move(data);
    }
}
}  // namespace graphics::vk_renderer
