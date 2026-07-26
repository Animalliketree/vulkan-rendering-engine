#include "vk_swapchain.hpp"

#include <cassert>
#include <cstdint>
#include <volk.h>

#include "../../src/utils/log.hpp"
#include "vk_fn.hpp"

namespace graphics {
SwapchainManager::SwapchainManager(
    const GraphicsContext& context,
    utils::Logger& logger
) noexcept : logger_(logger), ctx_(context) {
#ifdef _DEBUG
    logger_.log(utils::Logger::Rank::Debug, "Called SwapchainManager::SwapchainManager()");
#endif
    constexpr VkFormat candidate_depth_fmts[] = {
        VK_FORMAT_D32_SFLOAT,
        VK_FORMAT_D32_SFLOAT_S8_UINT,
        VK_FORMAT_D24_UNORM_S8_UINT,
    };

    constexpr int n_candidates = sizeof(candidate_depth_fmts) / sizeof(VkFormat);

    swapchain_ = create_swapchain(ctx_.physical_device(), ctx_.device(), ctx_.surface())
        .expect("Should have created swapchain");

    create_image_views();

    depth_format_ = ctx_.find_desired_format<n_candidates>(
        candidate_depth_fmts,
        VK_IMAGE_TILING_OPTIMAL,
        VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT
    );

    depth_image_ = create_image(
        ctx_.device(),
        ctx_.graphics_queue_family_index(),
        depth_format_,
        swapchain_.extent
    ).expect("Should have created depth image");

    VkMemoryRequirements mem_req;
    vkGetImageMemoryRequirements(ctx_.device(), depth_image_, &mem_req);

    const VkMemoryAllocateInfo alloc_info{
        .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
        .pNext = nullptr,
        .allocationSize = mem_req.size,
        .memoryTypeIndex = ctx_.find_memory_type(
            mem_req.memoryTypeBits,
            VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT
            | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT
        ),
    };

    vkAllocateMemory(ctx_.device(), &alloc_info, nullptr, &depth_memory_);
    vkBindImageMemory(ctx_.device(), depth_image_, depth_memory_, 0);

    depth_view_ = create_image_view(
        ctx_.device(),
        depth_image_,
        depth_format_,
        VK_IMAGE_ASPECT_DEPTH_BIT
    ).expect("Should have created depth image view");

    for (uint32_t i = 0; i < kMaxFramesInFlight; i++) {
        sem_image_[i] = create_semaphore(ctx_.device())
            .expect("Should have created a semaphore");
    }

    for (uint32_t i = 0; i < swapchain_.images.size(); i++) {
        sem_submit_.push_back(create_semaphore(ctx_.device())
            .expect("Should have created a semaphore"));
    }
}

SwapchainManager::~SwapchainManager() noexcept {
#ifdef _DEBUG
    logger_.log(utils::Logger::Rank::Debug, "Called SwapchainManager()::~SwapchainManager()");
#endif
    ctx_.wait_idle();

    vkDestroyImageView(ctx_.device(), depth_view_,   nullptr);
    vkDestroyImage    (ctx_.device(), depth_image_,  nullptr);
    vkFreeMemory      (ctx_.device(), depth_memory_, nullptr);

    for (VkSemaphore sem : sem_image_)  vkDestroySemaphore(ctx_.device(), sem,   nullptr);
    for (VkSemaphore sem : sem_submit_) vkDestroySemaphore(ctx_.device(), sem,   nullptr);
    for (VkImageView view : image_views)      vkDestroyImageView(ctx_.device(), view,  nullptr);

    vkDestroySwapchainKHR(ctx_.device(), swapchain_.swapchain, nullptr);
}

uint32_t
SwapchainManager::next_image() noexcept {
    uint32_t next_i;
    VkResult r = vkAcquireNextImageKHR(
        ctx_.device(),
        swapchain_.swapchain,
        UINT64_MAX,
        sem_image_[frame_i_],
        nullptr,
        &next_i
    );
    if ((r & (VK_ERROR_OUT_OF_DATE_KHR | VK_SUBOPTIMAL_KHR)) != 0) {
        refresh();
        return UINT32_MAX;
    }
    assert(r == VK_SUCCESS);

    return next_i;
}

void
SwapchainManager::present_frame(
    const VkCommandBuffer cmd_buf,
    const uint32_t img_i,
    const VkFence fence
) noexcept {
    assert(cmd_buf != nullptr && img_i < swapchain_.images.size());

    constexpr VkPipelineStageFlags wait_dst_stage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    const VkSubmitInfo submit_info{
        .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
        .pNext                = nullptr,
        .waitSemaphoreCount   = 1,
        .pWaitSemaphores      = &sem_image_[frame_i_],
        .pWaitDstStageMask    = &wait_dst_stage,
        .commandBufferCount   = 1,
        .pCommandBuffers      = &cmd_buf,
        .signalSemaphoreCount = 1,
        .pSignalSemaphores    = &sem_submit_[img_i],
    };
    const VkPresentInfoKHR present_info{
        .sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,
        .pNext              = nullptr,
        .waitSemaphoreCount = 1,
        .pWaitSemaphores    = &sem_submit_[img_i],
        .swapchainCount     = 1,
        .pSwapchains        = &swapchain_.swapchain,
        .pImageIndices      = &img_i,
        .pResults           = nullptr,
    };

    vkQueueSubmit(ctx_.graphics_queue(), 1, &submit_info, fence);

    VkResult r = vkQueuePresentKHR(ctx_.graphics_queue(), &present_info);
    if ((r & (VK_ERROR_OUT_OF_DATE_KHR | VK_SUBOPTIMAL_KHR)) != 0) {
        refresh();
        return;
    }
    assert(r == VK_SUCCESS);

    frame_i_ = (frame_i_ + 1) % kMaxFramesInFlight;
}

void
SwapchainManager::refresh() noexcept {
#ifdef _DEBUG
    logger_.log(utils::Logger::Rank::Debug, "Refreshing swapchain");
#endif
    VkSwapchainKHR old_swapchain = swapchain_.swapchain;
    swapchain_ = create_swapchain(
        ctx_.physical_device(),
        ctx_.device(),
        ctx_.surface(), 
        old_swapchain
    ).expect("Should have created a new swapchain");

    vkDestroySwapchainKHR(ctx_.device(), old_swapchain, nullptr);

    create_image_views();

    vkDestroyImageView(ctx_.device(), depth_view_, nullptr);
    vkDestroyImage(ctx_.device(), depth_image_, nullptr);
    vkFreeMemory(ctx_.device(), depth_memory_, nullptr);

    depth_image_ = create_image(
        ctx_.device(),
        ctx_.graphics_queue_family_index(),
        depth_format_,
        swapchain_.extent
    ).expect("Should have created depth image");

    VkMemoryRequirements mem_req;
    vkGetImageMemoryRequirements(ctx_.device(), depth_image_, &mem_req);

    const VkMemoryAllocateInfo alloc_info{
        .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
        .pNext = nullptr,
        .allocationSize = mem_req.size,
        .memoryTypeIndex = ctx_.find_memory_type(
            mem_req.memoryTypeBits,
            VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT
            | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT
        ),
    };

    vkAllocateMemory(ctx_.device(), &alloc_info, nullptr, &depth_memory_);
    vkBindImageMemory(ctx_.device(), depth_image_, depth_memory_, 0);

    depth_view_ = create_image_view(
        ctx_.device(),
        depth_image_,
        depth_format_,
        VK_IMAGE_ASPECT_DEPTH_BIT
    ).expect("Should have created depth image view");
}

void
SwapchainManager::create_image_views() noexcept {
#ifdef _DEBUG
    logger_.log(utils::Logger::Rank::Debug, "Creating swapchain image views");
#endif
    for (VkImageView view : image_views) vkDestroyImageView(ctx_.device(), view, nullptr);
    image_views.clear();

    for (VkImage img : swapchain_.images) {
        image_views.push_back(create_image_view(
            ctx_.device(),
            img,
            swapchain_.format.format,
            VK_IMAGE_ASPECT_COLOR_BIT
        ).expect("Should have created image view"));
    }
}
}  // namespace graphics
