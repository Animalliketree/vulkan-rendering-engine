/*
 * This file is part of the Vulkan Rendering Engine.
 *
 * Developed for Animalliketree's game engine.
 * 
 * This program uses the MIT license; see the LICENSE file at the root
 * directory of this repository for more details.
 */

#include "../../src/graphics/vulkan_renderer.hpp"
#include "../../src/utils/mesh_types.hpp"
#include "../../src/utils/log.hpp"
#include "vk_fn.hpp"
#include "vk_swapchain.hpp"

#include <SDL3/SDL_vulkan.h>

#include <cassert>
#include <cstdint>

#include <vector>
#include <volk.h>
#include <vulkan/vulkan_core.h>

#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include <glm/ext/matrix_clip_space.hpp>
#include <glm/ext/matrix_transform.hpp>
#include <glm/ext/vector_float3.hpp>
#include <glm/trigonometric.hpp>

#include "../../src/app.hpp"
#include "../../src/graphics/common.hpp"
#include "../../src/utils/fs.hpp"
#include "../../src/utils/string.hpp"

namespace {
const utils::string::IStringPool::SID sid_kShaderFile = utils::string::IStringPool::get()
    .intern("/home/arboivin/alix-baque/maison/projets/voxel-engine/appdata/graphics.spv");

const utils::SharedVertex MODEL {
    {utils::Vertex
        {glm::vec3(-0.5f, -0.5f, -0.25f), glm::vec3(1.0f, 0.0f, 0.0f), {.0f, .0f}},
        {glm::vec3(-0.5f, 0.5f, -0.25f), glm::vec3(0.0f, 1.0f, 0.0f), {.0f, .0f}},
        {glm::vec3(0.5f, -0.5f, -0.25f), glm::vec3(0.0f, 0.0f, 1.0f), {.0f, .0f}},
        {glm::vec3(0.5f, 0.5f, -0.25f), glm::vec3(1.0f, 1.0f, 1.0f), {.0f, .0f}},

        {glm::vec3{-0.5f, -0.5f, 0.25f}, glm::vec3{1.0f, 0.0f, 0.0f}, {.0f, .0f}},
        {glm::vec3{-0.5f, 0.5f, 0.25f}, glm::vec3{0.0f, 1.0f, 0.0f}, {.0f, .0f}},
        {glm::vec3{0.5f, -0.5f, 0.25f}, glm::vec3{0.0f, 0.0f, 1.0f}, {.0f, .0f}},
        {glm::vec3{0.5f, 0.5f, 0.25f}, glm::vec3{1.0f, 1.0f, 1.0f}, {.0f, .0f}},
    },
    {
        0, 2, 3, 3, 1, 0,
        4, 6, 7, 7, 5, 4,
    },
};
}  // namespace

namespace graphics {
VulkanRenderer::VulkanRenderer(app::App& platform, utils::Logger& logger) noexcept :
    logger_(logger),
    context_(platform, logger_),
    swapchain_(context_, logger_),
    cam_(glm::vec3{2.0f}, glm::vec3{0.0f}, {0.0f, 0.0f, 1.0f})
{
#ifdef _DEBUG
    logger_.log(utils::Logger::Rank::Debug, "Called VulkanRenderer::VulkanRenderer()");
#endif
    //for (uint16_t i = 0; i < MAX_UNIQUE_MESHES; ++i) valid_ids_.enqueue(i);

    draw_fences_.resize(swapchain_.kMaxFramesInFlight);
    for (size_t i = 0; i < draw_fences_.size(); ++i)
        draw_fences_[i] = create_fence(context_.device()).expect("Should have created a fence");

    vertex_buffer_ = context_.load_data_onto_device(
        MODEL.vertices.data(),
        MODEL.vertices.size(),
        VK_BUFFER_USAGE_VERTEX_BUFFER_BIT
    ).expect("Should have loaded vertex data onto device");
    index_buffer_ = context_.load_data_onto_device(
        MODEL.indices.data(),
        MODEL.indices.size(),
        VK_BUFFER_USAGE_INDEX_BUFFER_BIT
    ).expect("Should have loaded index data onto device");

    create_uniform_buffers();
    descriptor_pool_ = create_descriptor_pool(
        context_.device(),
        VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
        SwapchainManager::kMaxFramesInFlight
    ).expect("Should have created the descriptor pool");

    constexpr VkDescriptorSetLayoutBinding ubo_binding{
        .binding = 0,
        .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
        .descriptorCount = 1,
        .stageFlags = VK_SHADER_STAGE_VERTEX_BIT,
        .pImmutableSamplers = nullptr,
    };

    descriptor_set_layout_ = create_descriptor_set_layout(context_.device(), 1, &ubo_binding)
        .expect("Should have created descriptor set layout");
    create_descriptor_sets();

    utils::fs::FileStream file;
    file.open_binary(utils::string::IStringPool::get().find(sid_kShaderFile));
    std::vector<uint8_t> code;
    file.read_to_end(code);

    GraphicsPipelineConfig graphics_pipeline_config{
        create_shader_module(context_.device(), code)
            .expect("Should have created the graphics shader module"),
        {
            0.0f,
            0.0f,
            static_cast<float>(swapchain_.extent().width),
            static_cast<float>(swapchain_.extent().height),
            0.0f,
            1.0f,
        },
        {{0, 0}, swapchain_.extent()},
        swapchain_.surface_format().format,
        swapchain_.depth_format(),
        create_pipeline_layout(
            context_.device(),
            1,
            &descriptor_set_layout_,
            0,
            nullptr
        ).expect("Should have created graphics pipeline layout"),
    };

    graphics_pipeline_ = create_graphics_pipeline(context_.device(), graphics_pipeline_config)
        .expect("Should have created graphics pipeline");

    command_buffers_ = create_command_buffers(
        context_.device(),
        context_.command_pool(),
        VK_COMMAND_BUFFER_LEVEL_PRIMARY,
        SwapchainManager::kMaxFramesInFlight
    ).expect("Should have created command buffers");

/*
    utils::fs::FileStream rt_file;
    rt_file.open_binary(
        "/home/arboivin/alix-baque/maison/projets/voxel-engine/appdata/rt.spv"
    ).expect("Should have opened rt.spv");
    std::vector<uint8_t> rt_code;
    rt_file.read_to_end(rt_code).expect("Should have read ray tracing shader file to end");

    rt_module_ = create_shader_module(context_.device(), rt_code)
        .expect("Should have created ray tracing shader module");

    VkDescriptorSetLayoutBinding rt_bindings[] = {
        VkDescriptorSetLayoutBinding{
            .binding = 0,
            .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
            .descriptorCount = 1,
            .stageFlags = VK_SHADER_STAGE_RAYGEN_BIT_KHR,
            .pImmutableSamplers = nullptr,
        },
        VkDescriptorSetLayoutBinding{
            .binding = 1,
            .descriptorType = VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR,
            .descriptorCount = 1,
            .stageFlags = VK_SHADER_STAGE_ALL,
            .pImmutableSamplers = nullptr,
        },
    };

    rt_descriptor_set_layout_ = create_descriptor_set_layout(
        context_.device(),
        std::size(rt_bindings),
        rt_bindings
    ).expect("Should have created ray tracing descriptor set layout");

    rt_pipeline_layout_ = create_pipeline_layout(
        context_.device(),
        1,
        &rt_descriptor_set_layout_,
        0,
        nullptr
    ).expect("Should have created the ray tracing pipeline layout");

    RayTracingPipelineConfig rt_config{
        .rgen_module = rt_module_,
        .rgen_name = "rgenMain",
        .triangle_rchit_module = rt_module_,
        .triangle_rchit_name = "rchitMain",
        .aabb_rchit_module = nullptr,
        .aabb_rchit_name = "",
        .rmiss_module = rt_module_,
        .rmiss_name = "rmissMain",
        .layout = rt_pipeline_layout_,
    };

    rt_pipeline_ = create_ray_tracing_pipeline(context_.device(), rt_config)
        .expect("Should have created the ray tracing pipeline");*/
}

VulkanRenderer::~VulkanRenderer() noexcept {
#ifdef _DEBUG
    logger_.log(utils::Logger::Rank::Debug, "Called VulkanRenderer::~VulkanRenderer()");
#endif
    context_.wait_idle();

    vkDestroyPipeline(      context_.device(), graphics_pipeline_.pipeline,      nullptr);
    vkDestroyPipelineLayout(context_.device(), graphics_pipeline_.layout,        nullptr);
    vkDestroyShaderModule(  context_.device(), graphics_pipeline_.shader_module, nullptr);

    vkDestroyDescriptorSetLayout(context_.device(), descriptor_set_layout_, nullptr);
    vkDestroyDescriptorPool(     context_.device(), descriptor_pool_,       nullptr);

    for (BufferHandle buf : uniform_buffers_) {
        vkUnmapMemory(  context_.device(), buf.memory);
        vkDestroyBuffer(context_.device(), buf.buffer, nullptr);
        vkFreeMemory(   context_.device(), buf.memory, nullptr);
    }

    vkDestroyBuffer(context_.device(), index_buffer_.buffer,  nullptr);
    vkDestroyBuffer(context_.device(), vertex_buffer_.buffer, nullptr);
    vkFreeMemory(context_.device(), index_buffer_.memory,  nullptr);
    vkFreeMemory(context_.device(), vertex_buffer_.memory, nullptr);

    for (VkFence fence : draw_fences_) vkDestroyFence(context_.device(), fence, nullptr);
}

void
VulkanRenderer::transition_image_layout(
    const uint32_t frame_i,
    const VkImage& img,
    const VkImageLayout old_layout,
    const VkImageLayout new_layout,
    const VkAccessFlags2 src_access_mask,
    const VkAccessFlags2 dst_access_mask,
    const VkPipelineStageFlags2 src_stage_mask,
    const VkPipelineStageFlags2 dst_stage_mask,
    const VkImageAspectFlags aspect
) noexcept {
    const VkImageMemoryBarrier2
    barrier{
        .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
        .pNext               = nullptr,
        .srcStageMask        = src_stage_mask,
        .srcAccessMask       = src_access_mask,
        .dstStageMask        = dst_stage_mask,
        .dstAccessMask       = dst_access_mask,
        .oldLayout           = old_layout,
        .newLayout           = new_layout,
        .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .image               = img,
        .subresourceRange    = {aspect, 0, 1, 0, 1},
    };
    const VkDependencyInfo
    dep_info{
        .sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
        .pNext                    = nullptr,
        .dependencyFlags          = 0,
        .memoryBarrierCount       = 0,
        .pMemoryBarriers          = nullptr,
        .bufferMemoryBarrierCount = 0,
        .pBufferMemoryBarriers    = nullptr,
        .imageMemoryBarrierCount  = 1,
        .pImageMemoryBarriers     = &barrier,
    };

    vkCmdPipelineBarrier2(command_buffers_[frame_i], &dep_info);
}

void
VulkanRenderer::record_command_buffer(
    const FrameRenderTarget target,
    const uint32_t frame_i
) noexcept {
    constexpr VkClearValue col_value{ .color = {{0.0f, 0.0f, 0.0f, 1.0f}} };
    constexpr VkClearValue depth_value{ .depthStencil = {1.0f, 0} };

    constexpr VkCommandBufferBeginInfo begin_info{
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
        .pNext = nullptr,
        .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT,
        .pInheritanceInfo = nullptr,
    };
    const VkRenderingAttachmentInfo col_attach_info{
        .sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
        .pNext = nullptr,
        .imageView = target.colour_image_view,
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
        .imageView = target.depth_image_view,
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
        .renderArea = {{0, 0}, target.extent},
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
        .width = static_cast<float>(target.extent.width),
        .height = static_cast<float>(target.extent.height),
        .minDepth = 0.0f, .maxDepth = 1.0f,
    };
    const VkRect2D scissor = {VkOffset2D{0, 0}, target.extent};

#ifndef NDEBUG
    assert(vkResetCommandBuffer(target.cmd_buf, 0) == VK_SUCCESS);
    assert(vkBeginCommandBuffer(target.cmd_buf, &begin_info) == VK_SUCCESS);
#else
    vkResetCommandBuffer(target.cmd_buf, 0);
    vkBeginCommandBuffer(target.cmd_buf, &begin_info);
#endif
    transition_image_layout(
        frame_i,
        target.colour_image,
        VK_IMAGE_LAYOUT_UNDEFINED,
        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        {},
        VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
        VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
        VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
        VK_IMAGE_ASPECT_COLOR_BIT
    );
    transition_image_layout(
        frame_i,
        target.depth_image,
        VK_IMAGE_LAYOUT_UNDEFINED,
        VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL,
        VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
        VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
        VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT,
        VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT,
        VK_IMAGE_ASPECT_DEPTH_BIT
    );

    vkCmdBeginRendering(target.cmd_buf, &render_info);

    vkCmdBindPipeline(
        target.cmd_buf,
        VK_PIPELINE_BIND_POINT_GRAPHICS,
        graphics_pipeline_.pipeline
    );
    vkCmdBindVertexBuffers(target.cmd_buf, 0, 1, &vertex_buffer_.buffer, &vertex_buffer_.offset);

    vkCmdBindIndexBuffer(
        target.cmd_buf,
        index_buffer_.buffer,
        index_buffer_.offset,
        VK_INDEX_TYPE_UINT32
    );

    vkCmdSetViewport(target.cmd_buf, 0, 1, &viewport);
    vkCmdSetScissor(target.cmd_buf, 0, 1, &scissor);
    vkCmdBindDescriptorSets(
        target.cmd_buf,
        VK_PIPELINE_BIND_POINT_GRAPHICS,
        graphics_pipeline_.layout,
        0,
        1,
        &descriptor_sets_[frame_i],
        0,
        nullptr
    );
    vkCmdDrawIndexed(target.cmd_buf, static_cast<uint32_t>(MODEL.indices.size()), 1, 0, 0, 0);
    vkCmdEndRendering(target.cmd_buf);

    transition_image_layout(
        frame_i,
        target.colour_image,
        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
        VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
        {},
        VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
        VK_PIPELINE_STAGE_2_BOTTOM_OF_PIPE_BIT,
        VK_IMAGE_ASPECT_COLOR_BIT
    );

    vkEndCommandBuffer(target.cmd_buf);
}

void
VulkanRenderer::update_uniform_buffer(
    const VkExtent2D extent,
    const uint32_t img_idx,
    const float dt
) noexcept {
    assert(img_idx != UINT32_MAX && dt >= 0);
    time += dt;

    const float aspect_ratio =
        static_cast<float>(extent.width)
        / static_cast<float>(extent.height);

    ShaderData data{
        .proj = glm::perspective(glm::radians(45.0f), aspect_ratio, 0.1f, 10.0f),
        .view = glm::lookAt(cam_.pos, cam_.dir, cam_.up),
        .model = glm::rotate(
            glm::mat4(1.0f),
            time * glm::radians(90.0f),
            glm::vec3(0.0f, 0.0f, 1.0f)
        ),
    };

    data.proj[1][1] *= -1;

    SDL_memcpy(
        uniform_buffer_maps_[img_idx % SwapchainManager::kMaxFramesInFlight],
        &data,
        sizeof(data)
    );
}

bool
VulkanRenderer::draw_frame(float dt) noexcept {
    uint32_t frame_i = swapchain_.current_frame();

    vkWaitForFences(context_.device(), 1, &draw_fences_[frame_i], VK_TRUE, UINT64_MAX);
    vkResetFences(context_.device(), 1, &draw_fences_[frame_i]);

    uint32_t img_i = swapchain_.next_image();

    update_uniform_buffer(swapchain_.extent(), img_i, dt);
    record_command_buffer({
        command_buffers_[frame_i],
        swapchain_.image(img_i),
        swapchain_.image_view(img_i),
        swapchain_.depth_image(),
        swapchain_.depth_image_view(),
        swapchain_.extent()
    }, frame_i);
    swapchain_.present_frame(command_buffers_[frame_i], img_i, draw_fences_[frame_i]);
    return true;
}
}  // namespace graphics::vk_renderer
