/*
 * This file is part of the Vulkan Rendering Engine.
 *
 * Developed for Animalliketree's game engine.
 * 
 * This program uses the MIT license; see the LICENSE file at the root
 * directory of this repository for more details.
 */

#ifndef SRC_GRAPHICS_VULKAN_CONTEXT_HPP_
#define SRC_GRAPHICS_VULKAN_CONTEXT_HPP_

#include <volk.h>

#include <cstdint>

#include "../../src/app.hpp"
#include "../../src/utils/result.hpp"
#include "common.hpp"
#include "../../src/utils/log.hpp"

namespace graphics {
class GraphicsContext {
 public:
    GraphicsContext(app::App&, utils::Logger&) noexcept;
    ~GraphicsContext();

    const VkInstance&
    instance() const noexcept { return instance_; }

    const VkPhysicalDevice&
    physical_device() const noexcept { return physical_device_.device; }

    uint32_t
    graphics_queue_family_index() const noexcept {
        return physical_device_.graphics_queue_family_index;
    }

    const VkDevice&
    device() const noexcept { return device_; }

    const VkSurfaceKHR&
    surface() const noexcept { return surface_; }

    const VkCommandPool&
    command_pool() const noexcept { return command_pool_; }

    const VkQueue&
    graphics_queue() const noexcept { return graphics_queue_; }

    template<int N>
    VkFormat
    find_desired_format(
        const VkFormat candidates[N],
        const VkImageTiling tiling,
        const VkFormatFeatureFlags features
    ) const noexcept;

    uint32_t
    find_memory_type(
        const uint32_t type_filter,
        const VkMemoryPropertyFlags prop_flags
    ) const noexcept;

    utils::Result<utils::None, VkResult>
    copy_buffer(
        const VkBuffer& src,
        const VkBuffer& dst,
        const VkDeviceSize buffer_size
    ) noexcept;

    template<class T>
    [[nodiscard("Buffer must be manually freed and destroyed")]]
    utils::Result<BufferHandle, VkResult>
    load_data_onto_device(
        const T* data,
        const size_t count,
        const VkBufferUsageFlags usage
    ) noexcept;

    void
    wait_idle() const noexcept;

 private:
    utils::Logger& logger_;
    VkInstance instance_ = nullptr;
    PhysicalDeviceInfo physical_device_{};
    VkDevice device_ = nullptr;
    VkSurfaceKHR surface_ = nullptr;
    VkCommandPool command_pool_ = nullptr;

    VkQueue graphics_queue_;
};
}  // namespace platform::graphics_wrapper

#endif  // SRC_GRAPHICS_VULKAN_CONTEXT_HPP_