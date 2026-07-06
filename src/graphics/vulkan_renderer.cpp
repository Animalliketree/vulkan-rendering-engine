/*
 * This file is part of the Vulkan Rendering Engine.
 *
 * Developed for Animalliketree's game engine.
 * 
 * This program uses the MIT license; see the LICENSE file at the root
 * directory of this repository for more details.
 */

#include "../../src/graphics/vulkan_renderer.hpp"

#include <SDL3/SDL_vulkan.h>
#include <cstddef>

#include <cassert>
#include <cstdint>

#include <array>
#include <chrono>
#include <vector>

#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include <glm/ext/matrix_clip_space.hpp>
#include <glm/ext/matrix_transform.hpp>
#include <glm/ext/vector_float3.hpp>
#include <glm/trigonometric.hpp>

#include "../../src/app.hpp"

namespace {
using Vertex = graphics::vk_renderer::Vertex;

std::array<Vertex, 8> kVertices = {Vertex
    {glm::vec3(-0.5f, -0.5f, -0.25f), glm::vec3(1.0f, 0.0f, 0.0f), {.0f, .0f}},
    {glm::vec3(-0.5f, 0.5f, -0.25f), glm::vec3(0.0f, 1.0f, 0.0f), {.0f, .0f}},
    {glm::vec3(0.5f, -0.5f, -0.25f), glm::vec3(0.0f, 0.0f, 1.0f), {.0f, .0f}},
    {glm::vec3(0.5f, 0.5f, -0.25f), glm::vec3(1.0f, 1.0f, 1.0f), {.0f, .0f}},

    {glm::vec3{-0.5f, -0.5f, 0.25f}, glm::vec3{1.0f, 0.0f, 0.0f}, {.0f, .0f}},
    {glm::vec3{-0.5f, 0.5f, 0.25f}, glm::vec3{0.0f, 1.0f, 0.0f}, {.0f, .0f}},
    {glm::vec3{0.5f, -0.5f, 0.25f}, glm::vec3{0.0f, 0.0f, 1.0f}, {.0f, .0f}},
    {glm::vec3{0.5f, 0.5f, 0.25f}, glm::vec3{1.0f, 1.0f, 1.0f}, {.0f, .0f}},
};

std::array<uint16_t, 12> kIndices = {
    0, 2, 3, 3, 1, 0,
    4, 6, 7, 7, 5, 4,
};
}  // namespace

typedef VkSurfaceKHR (*CreateSurface)(VkInstance);

namespace graphics::vk_renderer {
VulkanRenderer::VulkanRenderer(app::App& platform) noexcept {
#ifdef _DEBUG
    printf("Calling VulkanRenderer constructor\n");
#endif

    surface_ = platform.create_vulkan_surface(context_.instance_);

    create_swapchain(nullptr);
    create_image_views();
    create_command_pool();
    create_depth_resources();
    create_command_buffers();
    load_data_onto_device(kVertices, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, vertex_buffer_);
    load_data_onto_device(kIndices, VK_BUFFER_USAGE_INDEX_BUFFER_BIT, index_buffer_);
    create_uniform_buffers();
    create_descriptor_pool();
    create_descriptor_set_layout();
    create_descriptor_sets();
    create_graphics_pipeline();
    create_sync_objects();

    cam_ = Camera{glm::vec3{2.0f}, glm::vec3{0.0f}, {0.0f, 0.0f, 1.0f}};
}

VulkanRenderer::~VulkanRenderer() noexcept {
#ifdef _DEBUG
    printf("Calling VulkanRenderer destructor\n");
#endif
    context_.wait_idle();

    vkDestroyImageView(context_.device_, depth_image_.view, nullptr);
    vkDestroyImage(context_.device_, depth_image_.image, nullptr);
    vkFreeMemory(context_.device_, depth_image_.memory, nullptr);

    for (VkFence fence : draw_fences_) vkDestroyFence(context_.device_, fence, nullptr);
    for (VkSemaphore sem : sem_render_done_)
        vkDestroySemaphore(context_.device_, sem, nullptr);
    for (VkSemaphore sem : sem_present_done_)
        vkDestroySemaphore(context_.device_, sem, nullptr);

    vkDestroyPipeline(context_.device_, graphics_pipeline_.pipeline, nullptr);
    vkDestroyPipelineLayout(context_.device_, graphics_pipeline_.layout, nullptr);
    vkDestroyShaderModule(context_.device_, graphics_pipeline_.shader_module, nullptr);

    vkDestroyDescriptorSetLayout(context_.device_, descriptor_set_layout_, nullptr);
    vkDestroyDescriptorPool(context_.device_, descriptor_pool_, nullptr);

    for (BufferHandle buf : uniform_buffers_) {
        vkUnmapMemory(context_.device_, buf.memory);
        vkDestroyBuffer(context_.device_, buf.buffer, nullptr);
        vkFreeMemory(context_.device_, buf.memory, nullptr);
    }

    vkDestroyBuffer(context_.device_, index_buffer_.buffer, nullptr);
    vkFreeMemory(context_.device_, index_buffer_.memory, nullptr);
    vkDestroyBuffer(context_.device_, vertex_buffer_.buffer, nullptr);
    vkFreeMemory(context_.device_, vertex_buffer_.memory, nullptr);

    vkDestroyCommandPool(context_.device_, command_pool_, nullptr);

    for (VkImageView view : swapchain_.image_views)
        vkDestroyImageView(context_.device_, view, nullptr);
    vkDestroySwapchainKHR(context_.device_, swapchain_.swapchain, nullptr);
    SDL_Vulkan_DestroySurface(context_.instance_, surface_, nullptr);
}

void VulkanRenderer::copy_buffer(
    const VkBuffer& src,
    const VkBuffer& dst,
    const VkDeviceSize buffer_size
) noexcept {
#ifdef _DEBUG
    printf("Calling method VulkanRenderer::copyBuffer(src, dst, buffer_size)\n");
    assert(buffer_size > 0);
#endif
    VkCommandBuffer cmd_buf;
    const VkBufferCopy copy_info{0, 0, buffer_size};

    const VkCommandBufferAllocateInfo alloc_info{
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
        .pNext = nullptr,
        .commandPool = command_pool_,
        .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
        .commandBufferCount = 1,
    };
    constexpr VkCommandBufferBeginInfo begin_info{
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
        .pNext = nullptr,
        .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT,
        .pInheritanceInfo = nullptr,
    };
    const VkSubmitInfo submit_info{
        .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
        .pNext = nullptr,
        .waitSemaphoreCount = 0,
        .pWaitSemaphores = nullptr,
        .pWaitDstStageMask = nullptr,
        .commandBufferCount = 1,
        .pCommandBuffers = &cmd_buf,
        .signalSemaphoreCount = 0,
        .pSignalSemaphores = nullptr,
    };

#ifdef _DEBUG
    assert(vkAllocateCommandBuffers(context_.device_, &alloc_info, &cmd_buf) == VK_SUCCESS);
    assert(vkBeginCommandBuffer(cmd_buf, &begin_info) == VK_SUCCESS);
    vkCmdCopyBuffer(cmd_buf, src, dst, 1, &copy_info);
    assert(vkEndCommandBuffer(cmd_buf) == VK_SUCCESS);
    assert(vkQueueSubmit(context_.graphics_queue_, 1, &submit_info, nullptr) == VK_SUCCESS);
    assert(vkQueueWaitIdle(context_.graphics_queue_) == VK_SUCCESS);
#else
    vkAllocateCommandBuffers(context_.device_, &alloc_info, &cmd_buf);
    vkBeginCommandBuffer(cmd_buf, &begin_info);
    vkCmdCopyBuffer(cmd_buf, src, dst, 1, &copy_info);
    vkEndCommandBuffer(cmd_buf);
    vkQueueSubmit(context_.graphics_queue_, 1, &submit_info, nullptr);
    vkQueueWaitIdle(context_.graphics_queue_);
#endif
}

template<typename T, size_t N>
void VulkanRenderer::load_data_onto_device(
    const std::array<T, N> data,
    const VkBufferUsageFlags usage,
    BufferHandle& buf
) noexcept {
#ifdef _DEBUG
    printf("Calling method VulkanRenderer::loadDataOntoDevice(data, usage, buf)\n");
#endif
    VkDeviceSize buffer_size = sizeof(data[0]) * data.size();

    BufferHandle staging_buf = create_buffer(
        buffer_size,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
        VK_BUFFER_USAGE_TRANSFER_SRC_BIT
    );

    buf = create_buffer(
        buffer_size,
        VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
        usage | VK_BUFFER_USAGE_TRANSFER_DST_BIT
    );

    void* mem;
#ifdef _DEBUG
    assert(vkMapMemory(
        context_.device_,
        staging_buf.memory,
        staging_buf.offset,
        buffer_size,
        0,
        &mem
    ) == VK_SUCCESS);
#else
    vkMapMemory(context_.device_, staging_buf.memory, staging_buf.offset, buffer_size, 0, &mem);
#endif
    SDL_memcpy(mem, data.data(), buffer_size);
    vkUnmapMemory(context_.device_, staging_buf.memory);

    copy_buffer(staging_buf.buffer, buf.buffer, buffer_size);
    vkDestroyBuffer(context_.device_, staging_buf.buffer, nullptr);
    vkFreeMemory(context_.device_, staging_buf.memory, nullptr);
}

void VulkanRenderer::recreate_swapchain() noexcept {
#ifdef _DEBUG
    printf("Calling method VulkanRenderer::recreateSwapchain()\n");
#endif
    vkDeviceWaitIdle(context_.device_);
    create_swapchain(swapchain_.swapchain);
    create_image_views();
    create_depth_resources();
}

void VulkanRenderer::transition_image_layout(
    const VkImage& img,
    const VkImageLayout old_layout,
    const VkImageLayout new_layout,
    const VkAccessFlags2 src_access_mask,
    const VkAccessFlags2 dst_access_mask,
    const VkPipelineStageFlags2 src_stage_mask,
    const VkPipelineStageFlags2 dst_stage_mask,
    const VkImageAspectFlags aspect
) {
#ifdef _DEBUG
    printf("Calling method VulkanRenderer::transitionImageLayout()\n");
    assert(frame_i_ < command_buffers_.size() && command_buffers_[frame_i_] != nullptr);
#endif
    const VkImageMemoryBarrier2 barrier{
        .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
        .pNext = nullptr,
        .srcStageMask = src_stage_mask,
        .srcAccessMask = src_access_mask,
        .dstStageMask = dst_stage_mask,
        .dstAccessMask = dst_access_mask,
        .oldLayout = old_layout,
        .newLayout = new_layout,
        .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .image = img,
        .subresourceRange = {aspect, 0, 1, 0, 1},
    };
    const VkDependencyInfo dep_info{
        .sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
        .pNext = nullptr,
        .dependencyFlags = 0,
        .memoryBarrierCount = 0,
        .pMemoryBarriers = nullptr,
        .bufferMemoryBarrierCount = 0,
        .pBufferMemoryBarriers = nullptr,
        .imageMemoryBarrierCount = 1,
        .pImageMemoryBarriers = &barrier,
    };

    vkCmdPipelineBarrier2(command_buffers_[frame_i_], &dep_info);
}

void VulkanRenderer::record_command_buffer(uint32_t img_i) {
#ifdef _DEBUG
    printf("Calling method VulkanRenderer::recordCommandBuffer(img_i)\n");
    assert(img_i < swapchain_.image_views.size());
#endif
    const VkCommandBuffer& cmd_buf = command_buffers_[frame_i_];
    VkClearValue col_value;
    col_value.color = {0.0f, 0.0f, 0.0f, 1.0f};
    VkClearValue depth_value;
    depth_value.depthStencil = {1.0f, 0};

    constexpr VkCommandBufferBeginInfo begin_info{
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
        .pNext = nullptr,
        .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT,
        .pInheritanceInfo = nullptr,
    };
    const VkRenderingAttachmentInfo col_attach_info{
        .sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
        .pNext = nullptr,
        .imageView = swapchain_.image_views[img_i],
        .imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        .resolveMode = {},
        .resolveImageView = {},
        .resolveImageLayout = {},
        .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
        .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
        .clearValue = col_value,
    };
    const VkRenderingAttachmentInfo depth_attach_info{
        .sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
        .pNext = nullptr,
        .imageView = depth_image_.view,
        .imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL,
        .resolveMode = {},
        .resolveImageView = {},
        .resolveImageLayout = {},
        .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
        .storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE,
        .clearValue = depth_value,
    };
    const VkRenderingInfo render_info{
        .sType = VK_STRUCTURE_TYPE_RENDERING_INFO,
        .pNext = nullptr, .flags = 0,
        .renderArea = {{0, 0}, swapchain_.extent},
        .layerCount = 1,
        .viewMask = {},
        .colorAttachmentCount = 1,
        .pColorAttachments = &col_attach_info,
        .pDepthAttachment = &depth_attach_info,
        .pStencilAttachment = nullptr,
    };
    const VkViewport viewport = {
        .x = 0.0f,
        .y = 0.0f,
        .width = static_cast<float>(swapchain_.extent.width),
        .height = static_cast<float>(swapchain_.extent.height),
        .minDepth = 0.0f, .maxDepth = 1.0f,
    };
    const VkRect2D scissor = {VkOffset2D{0, 0}, swapchain_.extent};

#ifdef _DEBUG
    assert(vkBeginCommandBuffer(cmd_buf, &begin_info) == VK_SUCCESS);
#else
    vkBeginCommandBuffer(cmd_buf, &begin_info);
#endif
    transition_image_layout(
        swapchain_.images[img_i],
        VK_IMAGE_LAYOUT_UNDEFINED,
        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        {},
        VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
        VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
        VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
        VK_IMAGE_ASPECT_COLOR_BIT
    );
    transition_image_layout(
        depth_image_.image,
        VK_IMAGE_LAYOUT_UNDEFINED,
        VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL,
        VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
        VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
        VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT
        | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT,
        VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT
        | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT,
        VK_IMAGE_ASPECT_DEPTH_BIT
    );

    vkCmdBeginRendering(cmd_buf, &render_info);

    vkCmdBindPipeline(cmd_buf, VK_PIPELINE_BIND_POINT_GRAPHICS, graphics_pipeline_.pipeline);
    vkCmdBindVertexBuffers(cmd_buf, 0, 1, &vertex_buffer_.buffer, &vertex_buffer_.offset);

    vkCmdBindIndexBuffer(
        cmd_buf,
        index_buffer_.buffer,
        index_buffer_.offset,
        VK_INDEX_TYPE_UINT16
    );

    vkCmdSetViewport(cmd_buf, 0, 1, &viewport);
    vkCmdSetScissor(cmd_buf, 0, 1, &scissor);
    vkCmdBindDescriptorSets(
        cmd_buf,
        VK_PIPELINE_BIND_POINT_GRAPHICS,
        graphics_pipeline_.layout,
        0,
        1,
        &descriptor_sets_[frame_i_],
        0,
        nullptr
    );
    vkCmdDrawIndexed(cmd_buf, static_cast<uint32_t>(kIndices.size()), 1, 0, 0, 0);
    vkCmdEndRendering(cmd_buf);

    transition_image_layout(
        swapchain_.images[img_i],
        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
        VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
        {},
        VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
        VK_PIPELINE_STAGE_2_BOTTOM_OF_PIPE_BIT,
        VK_IMAGE_ASPECT_COLOR_BIT
    );

#ifdef _DEBUG
    assert(vkEndCommandBuffer(cmd_buf) == VK_SUCCESS);
#else
    vkEndCommandBuffer(cmd_buf);
#endif
}

using Time = std::chrono::system_clock::time_point;

void VulkanRenderer::update_uniform_buffer(uint32_t img_idx) {
#ifdef _DEBUG
    printf("Calling method VulkanRenderer::updateUniformBuffer(img_idx)\n");
    assert(swapchain_.swapchain != nullptr);
#endif
    const float aspect_ratio =
        static_cast<float>(swapchain_.extent.width)
        / static_cast<float>(swapchain_.extent.height);

    const Time end = std::chrono::high_resolution_clock::now();
    const float time = std::chrono::duration<float>(end - start_time_).count();

    ShaderData data{
        .proj = glm::perspective(glm::radians(45.0f), aspect_ratio, 0.1f, 10.0f),
        .view = glm::lookAt(cam_.pos, cam_.dir, cam_.up),
        .model = glm::rotate(
            glm::mat4(1.0f),
            time * glm::radians(90.0f),
            glm::vec3(0.0f, 0.0f, 1.0f)
        ),
    };

    data.proj[1][1] *= -1;  // GLM assumes inverted axis so we flip it

    SDL_memcpy(uniform_buffer_maps_[img_idx % kMaxFramesInFlight], &data, sizeof(data));
}

bool VulkanRenderer::draw_frame() {
#ifdef _DEBUG
    printf("Calling method VulkanRenderer::drawFrame()\n");
    assert(command_buffers_.size() == kMaxFramesInFlight);
    assert(uniform_buffers_.size() == kMaxFramesInFlight);

    assert(vkWaitForFences(
        context_.device_,
        1,
        &draw_fences_[frame_i_],
        VK_TRUE,
        UINT64_MAX
    ) == VK_SUCCESS);
    assert(vkResetFences(context_.device_, 1, &draw_fences_[frame_i_]) == VK_SUCCESS);
#else
    vkWaitForFences(context_.device_, 1, &draw_fences_[frame_i_], VK_TRUE, UINT64_MAX);
    vkResetFences(context_.device_, 1, &draw_fences_[frame_i_]);
#endif
    uint32_t img_i;

    VkResult r = vkAcquireNextImageKHR(
        context_.device_,
        swapchain_.swapchain,
        UINT64_MAX,
        sem_present_done_[frame_i_],
        nullptr,
        &img_i
    );
    if ((r & (VK_ERROR_OUT_OF_DATE_KHR | VK_SUBOPTIMAL_KHR)) != 0) {
        recreate_swapchain();
        return false;
    }
    assert(r == VK_SUCCESS);

    constexpr VkPipelineStageFlags wait_dst_stage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    const VkSubmitInfo submit_info{
        .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
        .pNext = nullptr,
        .waitSemaphoreCount = 1,
        .pWaitSemaphores = &sem_present_done_[frame_i_],
        .pWaitDstStageMask = &wait_dst_stage,
        .commandBufferCount = 1,
        .pCommandBuffers = &command_buffers_[frame_i_],
        .signalSemaphoreCount = 1,
        .pSignalSemaphores = &sem_render_done_[img_i],
    };
    const VkPresentInfoKHR present_info{
        .sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,
        .pNext = nullptr,
        .waitSemaphoreCount = 1,
        .pWaitSemaphores = &sem_render_done_[img_i],
        .swapchainCount = 1,
        .pSwapchains = &swapchain_.swapchain,
        .pImageIndices = &img_i,
        .pResults = nullptr,
    };

#ifdef _DEBUG
    assert(vkResetCommandBuffer(command_buffers_[frame_i_], 0) == VK_SUCCESS);
#else
    vkResetCommandBuffer(command_buffers_[frame_i_], 0);
#endif

    update_uniform_buffer(img_i);
    record_command_buffer(img_i);
#ifdef _DEBUG
    assert(vkQueueSubmit(
        context_.graphics_queue_,
        1,
        &submit_info,
        draw_fences_[frame_i_]
    ) == VK_SUCCESS);
#else
    vkQueueSubmit(context_.graphics_queue_, 1, &submit_info, draw_fences_[frame_i_]);
#endif
    r = vkQueuePresentKHR(context_.graphics_queue_, &present_info);
    if ((r & (VK_ERROR_OUT_OF_DATE_KHR | VK_SUBOPTIMAL_KHR)) != 0) {
        recreate_swapchain();
        return false;
    }
    assert(r == VK_SUCCESS);

    frame_i_ = (frame_i_ + 1) % kMaxFramesInFlight;
    return true;
}
}  // namespace graphics::vk_renderer
