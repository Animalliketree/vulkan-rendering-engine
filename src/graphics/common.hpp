#ifndef SRC_GRAPHICS_COMMON_HPP_
#define SRC_GRAPHICS_COMMON_HPP_

#include <cstdint>
#include <volk.h>

namespace graphics {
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
