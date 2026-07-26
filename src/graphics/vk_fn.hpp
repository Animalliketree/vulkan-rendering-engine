#ifndef SRC_GRAPHICS_VK_FN_HPP_
#define SRC_GRAPHICS_VK_FN_HPP_

#include <cstdint>
#include <volk.h>
#include <vector>
#include <vulkan/vulkan_core.h>

#include "../../src/utils/result.hpp"
#include "common.hpp"

namespace graphics {
template<class T>
using VulkanResult = utils::Result<T, VkResult>;

struct SwapchainHandle {
    VkSwapchainKHR swapchain = nullptr;
    std::vector<VkImage> images;
    VkSurfaceFormatKHR format;
    VkExtent2D extent;
    VkPresentModeKHR present_mode;
};

struct GraphicsPipelineConfig {
    VkShaderModule shader_module;
    VkViewport viewport;
    VkRect2D scissor;
    VkFormat swapchain_format;
    VkFormat depth_format;
    VkPipelineLayout layout;
};

struct RayTracingPipelineConfig {
    VkShaderModule   rgen_module;
    char const*      rgen_name;
    VkShaderModule   triangle_rchit_module;
    char const*      triangle_rchit_name;
    VkShaderModule   aabb_rchit_module;
    char const*      aabb_rchit_name;
    VkShaderModule   rmiss_module;
    char const*      rmiss_name;
    VkPipelineLayout layout;
};

[[nodiscard("Descriptor set layout must be manually destroyed")]]
VulkanResult<VkDescriptorSetLayout>
create_descriptor_set_layout(
    const VkDevice device,
    const uint32_t n_bindings,
    const VkDescriptorSetLayoutBinding* bindings
) noexcept;

[[nodiscard]]
VulkanResult<utils::None>
allocate_descriptor_sets(
    const VkDevice device,
    const VkDescriptorPool pool,
    const uint32_t count,
    const VkDescriptorSetLayout* layouts,
    VkDescriptorSet* sets
) noexcept;

[[nodiscard("Instance must be destroyed manually")]]
VulkanResult<VkInstance>
create_instance(const VkApplicationInfo& app_info) noexcept;

[[nodiscard("Swapchain has to be destroyed manually")]]
VulkanResult<SwapchainHandle>
create_swapchain(
    const VkPhysicalDevice physical_device,
    const VkDevice device,
    const VkSurfaceKHR surface,
    const VkSwapchainKHR old_swapchain = nullptr
) noexcept;

[[nodiscard("Image view must be manually destroyed")]]
VulkanResult<VkImageView>
create_image_view(
    const VkDevice device,
    const VkImage img,
    const VkFormat fmt,
    const VkImageAspectFlags aspect
) noexcept;

[[nodiscard("Command pool must be manually destroyed")]]
VulkanResult<VkCommandPool>
create_command_pool(const VkDevice device, const uint32_t queue_family_index) noexcept;

[[nodiscard("Descriptor pool must be manually destroyed")]]
VulkanResult<VkDescriptorPool>
create_descriptor_pool(
    const VkDevice device,
    const VkDescriptorType type,
    const uint32_t n_descriptors
) noexcept;

[[nodiscard("Pipeline layout must be manually destroyed")]]
VulkanResult<VkPipelineLayout>
create_pipeline_layout(
    const VkDevice device,
    const uint32_t n_set_layouts,
    const VkDescriptorSetLayout* layouts,
    const uint32_t n_push_constant_ranges,
    const VkPushConstantRange* push_constant_ranges
) noexcept;

[[nodiscard("Pipeline must be manually destroyed")]]
VulkanResult<PipelineHandle>
create_graphics_pipeline(const VkDevice device, const GraphicsPipelineConfig& config) noexcept;

[[nodiscard("Pipeline must be manually destroyed")]]
VulkanResult<VkPipeline>
create_ray_tracing_pipeline(
    const VkDevice device,
    const RayTracingPipelineConfig& config
) noexcept;

[[nodiscard("Semaphore must be manually destroyed")]]
VulkanResult<VkSemaphore>
create_semaphore(const VkDevice device) noexcept;

template<class _Int>
[[nodiscard("Shader module must be manually destroyed")]]
VulkanResult<VkShaderModule>
create_shader_module(const VkDevice device, const std::vector<_Int>& code) noexcept
    requires(std::is_integral_v<_Int>);

[[nodiscard("Buffer must be manually destroyed")]]
VulkanResult<BufferHandle>
create_buffer(
    const VkPhysicalDevice physical_device,
    const VkDevice device,
    const VkDeviceSize size,
    const VkMemoryPropertyFlags props,
    const VkBufferUsageFlags usage
) noexcept;

[[nodiscard("Image must be manually destroyed")]]
VulkanResult<VkImage>
create_image(
    const VkDevice device,
    const uint32_t queue_family_index,
    const VkFormat format,
    const VkExtent2D extent
) noexcept;

[[nodiscard("Command buffer must be manually destroyed")]]
VulkanResult<std::vector<VkCommandBuffer>>
create_command_buffers(
    const VkDevice device,
    const VkCommandPool pool,
    const VkCommandBufferLevel lvl,
    const uint32_t n_buffers
) noexcept;

[[nodiscard("Fence must be manually destroyed")]]
VulkanResult<VkFence>
create_fence(const VkDevice device) noexcept;
}  // namespace graphics

#endif  // SRC_GRAPHICS_VK_FN_HPP_
