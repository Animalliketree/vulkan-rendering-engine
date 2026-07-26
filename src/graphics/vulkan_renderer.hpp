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
#include <glm/ext/vector_float3.hpp>
#include <glm/trigonometric.hpp>
#include <glm/glm.hpp>
#include <unordered_map>
#include <vector>

#include "../../src/graphics/vk_context.hpp"
#include "../../src/app.hpp"
#include "../../src/graphics/common.hpp"
#include "../../src/graphics/vk_fn.hpp"
#include "../../src/graphics/vk_swapchain.hpp"
#include "../../src/utils/mesh_types.hpp"
#include "../../src/utils/dsa/static_queue.hpp"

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

enum class RenderingError {
    AlreadyExists,
};

union XYZ {
    float float3[3];
    struct {float x; float y; float z;};
};

struct Transform {
    XYZ pos = {{.0f, .0f, .0f}};
    XYZ scale = {{1.0f, 1.0f, 1.0f}};
    XYZ rotation = {{.0f, .0f, .0f}};
};

class VulkanRenderer {
 public:
    using MeshHandle = uint8_t;
    using InstanceHandle = uint16_t;

    static constexpr uint16_t MAX_UNIQUE_MESHES = 256;

    VulkanRenderer() = delete;

    explicit
    VulkanRenderer(app::App& platform, utils::Logger&) noexcept;

    ~VulkanRenderer() noexcept;

    /**
     * @brief Register a mesh to the GPU.
     * 
     * @param mesh 
     * @return utils::Result<MeshHandle, RenderingError> 
     */
    utils::Result<MeshHandle, RenderingError>
    register_mesh(utils::SharedVertex mesh) noexcept;

    /**
     * @brief Unregister a mesh from the GPU.
     * 
     */
    void
    unregister_mesh(const MeshHandle) noexcept;

    /**
     * @brief Create an instance of the specified mesh.
     *
     * The mesh handle must be valid.
     *
     * @return utils::Result<InstanceHandle, RenderingError> 
     */
    utils::Result<InstanceHandle, RenderingError>
    create_instance(MeshHandle, Transform) noexcept;

    /**
     * @brief Destroy an instance.
     * 
     */
    void
    destroy_instance(InstanceHandle) noexcept;

    /**
     * @brief Update an instance's transform data.
     *
     * The instance handle must be a valid instance.
     * 
     */
    void
    update_instance_transform(InstanceHandle, Transform) noexcept;

    /**
     * @brief Render the specified instances.
     * 
     * @param instances 
     * @param count 
     */
    void
    render_instances(const InstanceHandle* instances, const uint16_t count) noexcept;

    /**
     * @brief Draw the current frame.
     * 
     * @return true if successful
     * @return false if unsuccessful
     */
    bool
    draw_frame(float dt) noexcept;

 private:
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

    utils::Logger& logger_;

    GraphicsContext context_;
    SwapchainManager swapchain_;

    std::vector<VkFence> draw_fences_;

    // Command stuff
    std::vector<VkCommandBuffer> command_buffers_;

    VkDescriptorPool             descriptor_pool_          = nullptr;
    VkDescriptorSetLayout        descriptor_set_layout_    = nullptr;
    VkDescriptorSetLayout        rt_descriptor_set_layout_ = nullptr;
    std::vector<VkDescriptorSet> descriptor_sets_;

    PipelineHandle graphics_pipeline_{};

    VkShaderModule   rt_module_;
    VkPipeline       rt_pipeline_;
    VkPipelineLayout rt_pipeline_layout_;

    // Mesh registry
    // utils::dsa::StaticQueue<uint16_t, MAX_UNIQUE_MESHES> valid_ids_; 
    // std::unordered_map<MeshHandle, BufferHandle> mesh_buffers_;
    // std::unordered_map<InstanceHandle, MeshHandle> instances_;

    // Memory management
    BufferHandle vertex_buffer_{};
    BufferHandle index_buffer_{};
    std::vector<BufferHandle> uniform_buffers_;
    std::vector<void*> uniform_buffer_maps_;

    Camera cam_{};
    float time = 0.0f;
};
}  // namespace graphics::vk_renderer

#endif  // SRC_GRAPHICS_VULKAN_RENDERER_HPP_
