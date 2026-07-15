/*
 * This file is part of the Vulkan Rendering Engine.
 *
 * Developed for Animalliketree's game engine.
 * 
 * This program uses the MIT license; see the LICENSE file at the root
 * directory of this repository for more details.
 */

#ifndef SRC_GRAPHICS_VULKAN_RENDERER_HPP_
#define SRC_GRAPHICS_VULKAN_RENDERER_HPP_

#include <SDL3/SDL_video.h>

#include <cstdint>
#include <glm/ext/matrix_clip_space.hpp>
#include <glm/ext/matrix_transform.hpp>
#include <glm/trigonometric.hpp>
#include <vector>

#include <glm/ext/vector_float3.hpp>
#include <glm/glm.hpp>

#include "../../src/graphics/vk_context.hpp"
#include "../../src/app.hpp"
#include "common.hpp"
#include "vk_fn.hpp"
#include "vk_swapchain.hpp"

namespace graphics {
struct ShaderData {
    alignas(16) glm::mat4 proj;
    alignas(16) glm::mat4 view;
    alignas(16) glm::mat4 model;
};

struct Camera {
    glm::vec3 pos = glm::vec3(0.0f);
    glm::vec3 dir = glm::vec3(0.0f);
    glm::vec3 up = glm::vec3(0.0f);
};

class VulkanRenderer {
 public:
    VulkanRenderer() = delete;

    explicit
    VulkanRenderer(app::App& platform) noexcept;

    ~VulkanRenderer() noexcept;

    /**
     * @brief Draw the current frame.
     * 
     * @return true if successful
     * @return false if unsuccessful
     */
    bool
    draw_frame(float dt);

 private:
    static constexpr uint8_t kMaxFramesInFlight = 2;

    void
    create_image_views() noexcept;

    void
    create_uniform_buffers() noexcept;

    VulkanResult<utils::None>
    create_descriptor_sets() noexcept;

    void
    transition_image_layout(
        const uint32_t frame_i,
        const VkImage& img,
        const VkImageLayout old_layout,
        const VkImageLayout new_layout,
        const VkAccessFlags2 src_access_mask,
        const VkAccessFlags2 dst_access_mask,
        const VkPipelineStageFlags2 src_stage_mask,
        const VkPipelineStageFlags2 dst_stage_mask,
        const VkImageAspectFlags aspect
    ) noexcept;

    void
    record_command_buffer(const FrameRenderTarget target, const uint32_t frame_i) noexcept;

    void
    update_uniform_buffer(
        const VkExtent2D extent,
        const uint32_t img_idx,
        const float dt
    ) noexcept;

    GraphicsContext context_;
    SwapchainManager swapchain_;

    // Command stuff
    std::vector<VkCommandBuffer> command_buffers_;

    VkDescriptorPool descriptor_pool_ = nullptr;
    VkDescriptorSetLayout descriptor_set_layout_ = nullptr;
    std::vector<VkDescriptorSet> descriptor_sets_;

    PipelineHandle graphics_pipeline_{};

    Camera cam_{};

    // Memory management
    BufferHandle vertex_buffer_{};
    BufferHandle index_buffer_{};
    std::vector<BufferHandle> uniform_buffers_;
    std::vector<void*> uniform_buffer_maps_;

    float time = 0.0f;
};
}  // namespace graphics::vk_renderer

#endif  // SRC_GRAPHICS_VULKAN_RENDERER_HPP_
