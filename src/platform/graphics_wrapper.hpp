/*
 * This file is part of the Vulkan Rendering Engine.
 *
 * Developed for Animalliketree's game engine.
 * 
 * This program uses the MIT license; see the LICENSE file at the root
 * directory of this repository for more details.
 */

#ifndef SRC_PLATFORM_GRAPHICS_WRAPPER_
#define SRC_GRAPHICS_VULKAN_CONTEXT_HPP_

#include <volk.h>

#include <cstdint>
#include <vector>

namespace platform::graphics_wrapper{
class GraphicsContext{
 public:
    GraphicsContext();
    ~GraphicsContext();

    VkFormat find_desired_format(
        const std::vector<VkFormat>& candidates,
        const VkImageTiling tiling,
        const VkFormatFeatureFlags features
    ) const noexcept;

    uint32_t find_memory_type(
        const uint32_t type_filter,
        const VkMemoryPropertyFlags prop_flags
    ) const noexcept;

    void wait_idle() const noexcept;

    VkInstance instance_;
    VkPhysicalDevice physical_device_;
    VkDevice device_;

    uint32_t graphics_qf_idx_;
    VkQueue graphics_queue_;
 private:

    uint32_t get_queue_family_index(const VkPhysicalDevice device) const noexcept;

};
}  // namespace platform::graphics_wrapper

#endif  // SRC_PLATFORM_GRAPHICS_WRAPPER_