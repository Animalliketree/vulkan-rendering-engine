#ifndef SRC_GRAPHICS_COMMON_HPP_
#define SRC_GRAPHICS_COMMON_HPP_

#include <volk.h>

#include <glm/ext/vector_float3.hpp>
#include <glm/glm.hpp>

namespace graphics {
struct Vertex {
    glm::vec3 pos;
    glm::vec3 normal;
    glm::vec2 uv;

    static VkVertexInputBindingDescription get_binding_description() {
        return {0, sizeof(Vertex), VK_VERTEX_INPUT_RATE_VERTEX};
    }

    static std::array<VkVertexInputAttributeDescription, 3> get_attribute_description() {
        return {{
            {0, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Vertex, pos)},
            {1, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Vertex, normal)},
            {2, 0, VK_FORMAT_R32G32_SFLOAT, offsetof(Vertex, uv)}}};
    }
};

struct Voxel { glm::vec3 color; };

struct PipelineHandle {
    VkShaderModule shader_module = nullptr;
    VkPipelineLayout layout = nullptr;
    VkPipeline pipeline = nullptr;
};

struct BufferHandle {
    VkBuffer buffer = nullptr;
    VkDeviceSize offset = 0;
    VkDeviceMemory memory = nullptr;
};

struct FrameRenderTarget {
    VkCommandBuffer cmd_buf;
    VkImage colour_image;
    VkImageView colour_image_view;
    VkImage depth_image;
    VkImageView depth_image_view;
    VkExtent2D extent;
};

struct PhysicalDeviceInfo {
    VkPhysicalDevice device = nullptr;
    uint32_t graphics_queue_family_index = UINT32_MAX;
};
}  // namespace graphics
#endif  // SRC_GRAPHICS_COMMON_HPP_
