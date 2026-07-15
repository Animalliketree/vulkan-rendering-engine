/*
 * This file is part of the Vulkan Rendering Engine.
 *
 * Developed for Animalliketree's game engine.
 * 
 * This program uses the MIT license; see the LICENSE file at the root
 * directory of this repository for more details.
 */

#include "../../src/graphics/vk_context.hpp"
#include "vk_fn.hpp"

#include <SDL3/SDL_vulkan.h>
#include <cassert>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <vector>
#include <vulkan/vulkan_core.h>

#ifdef _DEBUG
#include <cstdio>
#endif

namespace {

constexpr char kAppTitle[] = "Game";
constexpr char kEngineTitle[] = "Hephaestus";

const std::vector<const char*> kRequiredDeviceExtensions = {
  VK_KHR_SWAPCHAIN_EXTENSION_NAME,
  VK_KHR_DYNAMIC_RENDERING_EXTENSION_NAME,
  VK_KHR_SHADER_DRAW_PARAMETERS_EXTENSION_NAME,
  VK_KHR_SYNCHRONIZATION_2_EXTENSION_NAME,
  VK_KHR_RAY_TRACING_PIPELINE_EXTENSION_NAME,
  VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME,
  VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME
};

bool
evaluate_physical_device_properties(VkPhysicalDevice device) noexcept {
#ifdef _DEBUG
    printf("Calling function evaluatePhysicalDeviceProperties(device)\n");
#endif
    assert(device != nullptr);

    VkPhysicalDeviceProperties props;
    vkGetPhysicalDeviceProperties(device, &props);

    return props.apiVersion >= VK_API_VERSION_1_4;
}

bool
evaluate_device_extensions(VkPhysicalDevice device) noexcept {
#ifdef _DEBUG
    printf("Calling function evaluateDeviceExtensions(device)\n");
    assert(device != nullptr);

    uint32_t num_ext = 0;
    assert(vkEnumerateDeviceExtensionProperties(device, nullptr, &num_ext, nullptr) == VK_SUCCESS);
    std::vector<VkExtensionProperties> extensions(num_ext);
    assert(vkEnumerateDeviceExtensionProperties(
        device,
        nullptr,
        &num_ext,
        extensions.data()
    ) == VK_SUCCESS);
#else
    uint32_t num_ext = 0;
    vkEnumerateDeviceExtensionProperties(device, nullptr, &num_ext, nullptr);
    std::vector<VkExtensionProperties> extensions(num_ext);
    vkEnumerateDeviceExtensionProperties(device, nullptr, &num_ext, extensions.data());
#endif

    for (const char* extension : kRequiredDeviceExtensions) {
        bool available = false;
        for (VkExtensionProperties prop : extensions) {
            if (strcmp(extension, prop.extensionName) == 0) {
                available = true;
                break;
            }
        }

        if (!available) {
            return false;
        }
    }

    return true;
}

bool
evaluate_physical_device_features(VkPhysicalDevice device) noexcept {
#ifdef _DEBUG
    printf("Calling function evaluatePhysicalDeviceFeatures(device)\n");
    assert(device != nullptr);
#endif

    VkPhysicalDeviceRayTracingPipelineFeaturesKHR rt_feats{
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_PIPELINE_FEATURES_KHR,
        .pNext = nullptr,
        .rayTracingPipeline = VK_TRUE,
        .rayTracingPipelineShaderGroupHandleCaptureReplay = VK_FALSE,
        .rayTracingPipelineShaderGroupHandleCaptureReplayMixed = VK_FALSE,
        .rayTracingPipelineTraceRaysIndirect = VK_TRUE,
        .rayTraversalPrimitiveCulling = VK_FALSE,
    };
    VkPhysicalDeviceExtendedDynamicStateFeaturesEXT dynamic_state_features{
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTENDED_DYNAMIC_STATE_FEATURES_EXT,
        .pNext = &rt_feats,
        .extendedDynamicState = VK_TRUE,
    };
    VkPhysicalDeviceVulkan13Features vk_1_3_features{
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES,
        .pNext = &dynamic_state_features,
        .robustImageAccess = VK_FALSE,
        .inlineUniformBlock = VK_FALSE,
        .descriptorBindingInlineUniformBlockUpdateAfterBind = VK_FALSE,
        .pipelineCreationCacheControl = VK_FALSE,
        .privateData = VK_FALSE,
        .shaderDemoteToHelperInvocation = VK_FALSE,
        .shaderTerminateInvocation = VK_FALSE,
        .subgroupSizeControl = VK_FALSE,
        .computeFullSubgroups = VK_FALSE,
        .synchronization2 = VK_TRUE,
        .textureCompressionASTC_HDR = VK_FALSE,
        .shaderZeroInitializeWorkgroupMemory = VK_FALSE,
        .dynamicRendering = VK_FALSE,
        .shaderIntegerDotProduct = VK_FALSE,
        .maintenance4 = VK_FALSE,
    };
    VkPhysicalDeviceFeatures2 features{
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2,
        .pNext = &vk_1_3_features,
        .features = {},
    };
    vkGetPhysicalDeviceFeatures2(device, &features);

    return !(
        dynamic_state_features.extendedDynamicState == VK_FALSE
        || vk_1_3_features.dynamicRendering == VK_FALSE
        || rt_feats.rayTracingPipeline == VK_FALSE
        || rt_feats.rayTracingPipelineTraceRaysIndirect == VK_FALSE
    );
}

uint32_t
get_queue_family_index(const VkInstance instance, const VkPhysicalDevice device) noexcept {
#ifdef _DEBUG
    printf("Calling method VulkanContext.getQueueFamilyIndex(VkPhysicalDevice device)\n");
#endif
    assert(device != nullptr && instance != nullptr);

    uint32_t num_props = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(device, &num_props, nullptr);
    assert(num_props > 0);
    std::vector<VkQueueFamilyProperties> props(num_props);
    vkGetPhysicalDeviceQueueFamilyProperties(device, &num_props, props.data());

    bool supports_graphics = false;
    for (uint32_t i = 0; i < props.size(); i++) {
        supports_graphics = SDL_Vulkan_GetPresentationSupport(instance, device, i);
        if (supports_graphics) return i;
    }

    return UINT32_MAX;
}

utils::Result<graphics::PhysicalDeviceInfo, VkResult>
get_physical_device(const VkInstance instance) noexcept {
    assert(instance != nullptr);

    graphics::PhysicalDeviceInfo info;

    uint32_t num_devices = 0;
    VkResult r = vkEnumeratePhysicalDevices(instance, &num_devices, nullptr);
    if (r != VK_SUCCESS) return utils::Err(r);
    if (num_devices < 1) abort();
    std::vector<VkPhysicalDevice> devices(num_devices);
    r = vkEnumeratePhysicalDevices(instance, &num_devices, devices.data());
    if (r != VK_SUCCESS) return utils::Err(r);


    for (VkPhysicalDevice device : devices) {
        if (!evaluate_physical_device_properties(device)
            || !evaluate_device_extensions(device)
            || !evaluate_physical_device_features(device)
        ) continue;

        uint32_t graphics_qf_idx = get_queue_family_index(instance, device);
        if (graphics_qf_idx == UINT32_MAX) continue;

        info.device = device;
        info.graphics_queue_family_index = graphics_qf_idx;
        return utils::Ok(info);
    }

    return utils::Err(VK_ERROR_UNKNOWN);
}

utils::Result<VkDevice, VkResult>
create_device(
    const VkPhysicalDevice physical_device,
    const VkPhysicalDeviceFeatures2& features_2,
    const VkDeviceQueueCreateInfo& queue_info
) noexcept {
#ifdef _DEBUG
    printf("Calling function create_device(physical_device, features_2, queue_info)\n");
#endif
    assert(physical_device != nullptr);

    VkDevice device;

    const VkDeviceCreateInfo device_info{
        .sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
        .pNext = &features_2,
        .flags = 0,
        .queueCreateInfoCount = 1,
        .pQueueCreateInfos = &queue_info,
        .enabledLayerCount = 0,
        .ppEnabledLayerNames = nullptr,
        .enabledExtensionCount = static_cast<uint32_t>(kRequiredDeviceExtensions.size()),
        .ppEnabledExtensionNames = kRequiredDeviceExtensions.data(),
        .pEnabledFeatures = nullptr,
    };

    VkResult r = vkCreateDevice(physical_device, &device_info, nullptr, &device);
    if (r != VK_SUCCESS) return utils::Err(r);
    else return utils::Ok(device);
}
}  // namespace

namespace graphics {
GraphicsContext::GraphicsContext(app::App& a) {
#ifdef _DEBUG
    printf("Calling GraphicsContext constructor\n");
#endif
    VkResult r = volkInitialize();
    if (r != VK_SUCCESS) abort();

    constexpr VkApplicationInfo kAppInfo{
        .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
        .pNext = nullptr,
        .pApplicationName = kAppTitle,
        .applicationVersion = VK_MAKE_VERSION(1, 0, 0),
        .pEngineName = kEngineTitle,
        .engineVersion = VK_MAKE_VERSION(1, 0, 0),
        .apiVersion = VK_API_VERSION_1_4,
    };

    instance_ = create_instance(kAppInfo).expect("Should have created the Vulkan instance");

    volkLoadInstance(instance_);

    physical_device_ = get_physical_device(instance_).expect("Should have chosen a valid physical device");

    constexpr float kQueuePriority = 0.5f;

    const VkDeviceQueueCreateInfo queue_info{
        .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
        .pNext = nullptr,
        .flags = 0,
        .queueFamilyIndex = physical_device_.graphics_queue_family_index,
        .queueCount = 1,
        .pQueuePriorities = &kQueuePriority,
    };
    VkPhysicalDeviceRayTracingPipelineFeaturesKHR rt_feats{
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_PIPELINE_FEATURES_KHR,
        .pNext = nullptr,
        .rayTracingPipeline = VK_TRUE,
        .rayTracingPipelineShaderGroupHandleCaptureReplay = VK_FALSE,
        .rayTracingPipelineShaderGroupHandleCaptureReplayMixed = VK_FALSE,
        .rayTracingPipelineTraceRaysIndirect = VK_FALSE,
        .rayTraversalPrimitiveCulling = VK_FALSE,
    };
    VkPhysicalDeviceExtendedDynamicStateFeaturesEXT extended_features{
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTENDED_DYNAMIC_STATE_FEATURES_EXT,
        .pNext = &rt_feats,
        .extendedDynamicState = VK_TRUE,
    };
    VkPhysicalDeviceVulkan13Features vk_1_3_features{
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES,
        .pNext = &extended_features,
        .robustImageAccess = VK_FALSE,
        .inlineUniformBlock = VK_FALSE,
        .descriptorBindingInlineUniformBlockUpdateAfterBind = VK_FALSE,
        .pipelineCreationCacheControl = VK_FALSE,
        .privateData = VK_FALSE,
        .shaderDemoteToHelperInvocation = VK_FALSE,
        .shaderTerminateInvocation = VK_FALSE,
        .subgroupSizeControl = VK_FALSE,
        .computeFullSubgroups = VK_FALSE,
        .synchronization2 = VK_TRUE,
        .textureCompressionASTC_HDR = VK_FALSE,
        .shaderZeroInitializeWorkgroupMemory = VK_FALSE,
        .dynamicRendering = VK_TRUE,
        .shaderIntegerDotProduct = VK_FALSE,
        .maintenance4 = VK_FALSE,
    };
    VkPhysicalDeviceFeatures2 features_2{
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2,
        .pNext = &vk_1_3_features,
        .features = {},
    };

    device_ = create_device(physical_device_.device, features_2, queue_info)
        .expect("Should have created logical device");

    vkGetDeviceQueue(device_, physical_device_.graphics_queue_family_index, 0, &graphics_queue_);
    assert(graphics_queue_ != nullptr);

    surface_ = a.create_vulkan_surface(instance_);
    command_pool_ = create_command_pool(device_, physical_device_.graphics_queue_family_index)
        .expect("Should have created command pool");
}

GraphicsContext::~GraphicsContext() {
#ifdef _DEBUG
    printf("Calling GraphicsContext destructor\n");
#endif
    vkDeviceWaitIdle(device_);
    SDL_Vulkan_DestroySurface(instance_, surface_, nullptr);
    vkDestroyCommandPool(device_, command_pool_, nullptr);
    vkDestroyDevice(device_, nullptr);
    vkDestroyInstance(instance_, nullptr);
}

template<int N>
VkFormat
GraphicsContext::find_desired_format(
    const VkFormat candidates[N],
    const VkImageTiling tiling,
    const VkFormatFeatureFlags features
) const noexcept {
#ifdef _DEBUG
    printf("Calling method VulkanContext::findDesiredFormat(candidates, tiling, features)\n");
#endif
    for (int i = 0; i < N; ++i) {
        VkFormatProperties props;
        vkGetPhysicalDeviceFormatProperties(physical_device_.device, candidates[i], &props);

        if (
            tiling == VK_IMAGE_TILING_LINEAR
            && (props.linearTilingFeatures & features) == features
        ) {
            return candidates[i];
        } else if (
            tiling == VK_IMAGE_TILING_OPTIMAL
            && (props.optimalTilingFeatures & features) == features
        ) {
            return candidates[i];
        }
    }

    std::abort();  // Failed to find a valid format from the list
}

uint32_t
GraphicsContext::find_memory_type(
    const uint32_t type_filter,
    const VkMemoryPropertyFlags prop_flags
) const noexcept {
#ifdef _DEBUG
    printf("Calling method VulkanContext::findMemoryType(type_filter, prop_flags)\n");
#endif
    VkPhysicalDeviceMemoryProperties props;
    vkGetPhysicalDeviceMemoryProperties(physical_device_.device, &props);

    for (uint32_t i = 0; i < props.memoryTypeCount; i++) {
        if (
            (type_filter & (1 << i))
            && (props.memoryTypes[i].propertyFlags & prop_flags) == prop_flags
        ) return i;
    }

    std::abort();
}

VulkanResult<utils::None>
GraphicsContext::copy_buffer(
    const VkBuffer& src,
    const VkBuffer& dst,
    const VkDeviceSize buffer_size
) noexcept {
#ifdef _DEBUG
    printf("Calling method GraphicsContext::copy_buffer(src, dst, buffer_size)\n");
#endif
    assert(buffer_size > 0 && src && dst);

    const VkBufferCopy copy_info{0, 0, buffer_size};
    VkResult r;

    VkCommandBuffer cmd_buf;

    const VkCommandBufferAllocateInfo alloc_info{
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
        .pNext = nullptr,
        .commandPool = command_pool_,
        .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
        .commandBufferCount = 1,
    };
    constexpr VkCommandBufferBeginInfo begin_info{
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
        .pNext = nullptr,
        .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT,
        .pInheritanceInfo = nullptr,
    };
    const VkSubmitInfo submit_info{
        .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
        .pNext = nullptr,
        .waitSemaphoreCount = 0,
        .pWaitSemaphores = nullptr,
        .pWaitDstStageMask = nullptr,
        .commandBufferCount = 1,
        .pCommandBuffers = &cmd_buf,
        .signalSemaphoreCount = 0,
        .pSignalSemaphores = nullptr,
    };

    r = vkAllocateCommandBuffers(device_, &alloc_info, &cmd_buf);
    if (r != VK_SUCCESS) return utils::Err(r);
    r = vkBeginCommandBuffer(cmd_buf, &begin_info);
    if (r != VK_SUCCESS) return utils::Err(r);

    vkCmdCopyBuffer(cmd_buf, src, dst, 1, &copy_info);

    r = vkEndCommandBuffer(cmd_buf);
    if (r != VK_SUCCESS) return utils::Err(r);
    r = vkQueueSubmit(graphics_queue_, 1, &submit_info, nullptr);
    if (r != VK_SUCCESS) return utils::Err(r);
    r = vkQueueWaitIdle(graphics_queue_);
    if (r != VK_SUCCESS) return utils::Err(r);

    return utils::Ok<utils::None>{};
}

template<typename T, size_t N>
VulkanResult<BufferHandle>
GraphicsContext::load_data_onto_device(
    const std::array<T, N> data,
    const VkBufferUsageFlags usage
) noexcept {
#ifdef _DEBUG
    printf("Calling method GraphicsContext::load_data_onto_device(data, usage, buf)\n");
#endif
    constexpr VkDeviceSize buffer_size = sizeof(data[0]) * data.size();

    BufferHandle staging_buf = create_buffer(
        physical_device_.device,
        device_,
        buffer_size,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
        VK_BUFFER_USAGE_TRANSFER_SRC_BIT
    ).expect("Should have created staging buffer");

    BufferHandle buf = create_buffer(
        physical_device_.device,
        device_,
        buffer_size,
        VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
        usage | VK_BUFFER_USAGE_TRANSFER_DST_BIT
    ).expect("Should have created a buffer");

    void* mem;

    VkResult r = vkMapMemory(
        device_,
        staging_buf.memory,
        staging_buf.offset,
        buffer_size,
        0,
        &mem
    );
    if (r != VK_SUCCESS) return utils::Err(r);

    SDL_memcpy(mem, data.data(), buffer_size);
    vkUnmapMemory(device_, staging_buf.memory);

    copy_buffer(staging_buf.buffer, buf.buffer, buffer_size)
        .expect("Should have copied staging buffer to device");
    vkDestroyBuffer(device_, staging_buf.buffer, nullptr);
    vkFreeMemory(device_, staging_buf.memory, nullptr);

    return utils::Ok(buf);
}

void
GraphicsContext::wait_idle() const noexcept { vkDeviceWaitIdle(device_); }
}  // namespace platform::graphics_wrapper
