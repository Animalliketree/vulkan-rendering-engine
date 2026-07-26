#ifndef SRC_GRAPHICS_VK_SWAPCHAIN_HPP_
#define SRC_GRAPHICS_VK_SWAPCHAIN_HPP_

#include <volk.h>
#include <cstdint>
#include <vector>
#include <volk.h>
#include <vulkan/vulkan_core.h>

#include "../../src/utils/log.hpp"
#include "vk_context.hpp"
#include "vk_fn.hpp"

namespace graphics {
class SwapchainManager {
 public:
    static constexpr uint8_t kMaxFramesInFlight = 2;

    SwapchainManager(const GraphicsContext&, utils::Logger&) noexcept;
    ~SwapchainManager() noexcept;

    const VkExtent2D&
    extent() const noexcept { return swapchain_.extent; }

    const VkSurfaceFormatKHR&
    surface_format() const noexcept { return swapchain_.format; }

    const VkFormat&
    depth_format() const noexcept { return depth_format_; }

    const VkImage&
    depth_image() const noexcept { return depth_image_; }

    const VkImageView&
    depth_image_view() const noexcept { return depth_view_; }

    const VkImage&
    image(const uint32_t i) const noexcept { return swapchain_.images[i]; }

    const VkImageView&
    image_view(const uint32_t i) const noexcept { return image_views[i]; }

    /**
     * @brief Get the index of the next image to render.
     * 
     * @return uint32_t 
     */
    uint32_t
    next_image() noexcept;

    /**
     * @brief Return the current frame index.
     * 
     * @return uint32_t 
     */
    uint32_t
    current_frame() const noexcept { return frame_i_; }

    /**
     * @brief Present the current frame to the screen.
     * 
     * @param cmd_buf 
     * @param img_i 
     */
    void
    present_frame(
        const VkCommandBuffer cmd_buf,
        const uint32_t img_i,
        const VkFence fence
    ) noexcept;

    /**
     * @brief Refresh the swapchain.
     * 
     */
    void
    refresh() noexcept;

 private:
    void
    create_image_views() noexcept;

    utils::Logger& logger_;

    uint32_t frame_i_ = 0;

    const GraphicsContext& ctx_;

    SwapchainHandle swapchain_{};
    std::vector<VkImageView> image_views;

    VkSemaphore sem_image_[kMaxFramesInFlight];
    std::vector<VkSemaphore> sem_submit_;

    VkImage depth_image_ = nullptr;
    VkDeviceMemory depth_memory_ = nullptr;
    VkImageView depth_view_ = nullptr;
    VkFormat depth_format_;
};
}  // namespace graphics

#endif  // SRC_GRAPHICS_VK_SWAPCHAIN_HPP_
