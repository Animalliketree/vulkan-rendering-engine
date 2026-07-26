#include "vk_fn.hpp"

#include <SDL3/SDL_vulkan.h>
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <vector>
#include <volk.h>
#include <vulkan/vulkan_core.h>

#include "../../src/graphics/common.hpp"
#include "../../src/utils/mesh_types.hpp"

namespace {
#ifdef _DEBUG
const std::vector<char const*> kValidationLayers = {"VK_LAYER_KHRONOS_validation"};

bool
validation_layers_supported() {
    uint32_t num_props;
    vkEnumerateInstanceLayerProperties(&num_props, nullptr);
    std::vector<VkLayerProperties> layer_props(num_props);
    vkEnumerateInstanceLayerProperties(&num_props, layer_props.data());

    for (const char* target : kValidationLayers) {
        bool layer_available = false;
        for (VkLayerProperties layer : layer_props) {
            if (strcmp(target, layer.layerName) == 0) {
                layer_available = true;
                break;
            }
        }

        if (!layer_available)
            return false;
    }

    return true;
}
#endif

constexpr uint32_t WINDOW_WIDTH = 800;
constexpr uint32_t WINDOW_HEIGHT = 600;

template<class T>
inline T min(T a, T b) noexcept { return a <= b ? a : b; }

std::vector<const char*>
get_instance_extensions() noexcept {
    uint32_t num_instance_extensions;
    const char* const* instance_extensions = SDL_Vulkan_GetInstanceExtensions(
        &num_instance_extensions
    );
    assert(instance_extensions != nullptr);

    std::vector<const char*> ext_vec(num_instance_extensions);
    for (uint32_t i = 0; i < num_instance_extensions; ++i) {
        ext_vec[i] = instance_extensions[i];
    }

#ifdef _DEBUG
    ext_vec.push_back(VK_EXT_DEBUG_REPORT_EXTENSION_NAME);
#endif

    return ext_vec;
}

VkSurfaceFormatKHR
choose_from_list(const std::vector<VkSurfaceFormatKHR> fmts) noexcept {
    assert(fmts.size() > 0);
    const VkFormat kDesiredFmt = VK_FORMAT_B8G8R8A8_SRGB;
    for (VkSurfaceFormatKHR format : fmts) {
        if (format.format == kDesiredFmt) return format;
    }

    return fmts[0];
}

VkExtent2D
choose_swap_extent(const VkSurfaceCapabilitiesKHR& cap) noexcept {
    if (cap.currentExtent.width != UINT32_MAX)
        return cap.currentExtent;
    else return {
        std::clamp<uint32_t>(WINDOW_WIDTH, cap.minImageExtent.width, cap.maxImageExtent.width),
        std::clamp<uint32_t>(WINDOW_HEIGHT, cap.minImageExtent.height, cap.maxImageExtent.height)
    };
}

VkPresentModeKHR
choose_from_list(const std::vector<VkPresentModeKHR> modes) noexcept {
    assert(modes.size() > 0);

    const VkPresentModeKHR kDesiredMode = VK_PRESENT_MODE_MAILBOX_KHR;
    for (VkPresentModeKHR mode : modes) {
        if (mode == kDesiredMode) return mode;
    }

    return VK_PRESENT_MODE_FIFO_KHR;
}
}  // namespace

namespace graphics {
VulkanResult<VkDescriptorSetLayout>
create_descriptor_set_layout(
    const VkDevice device,
    const uint32_t n_bindings,
    const VkDescriptorSetLayoutBinding* bindings
) noexcept {
    VkDescriptorSetLayout layout;

    const VkDescriptorSetLayoutCreateInfo create_info{
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
        .pNext        = nullptr,
        .flags        = 0,
        .bindingCount = n_bindings,
        .pBindings    = bindings,
    };

    VkResult r = vkCreateDescriptorSetLayout(
        device,
        &create_info,
        nullptr,
        &layout
    );
    if (r != VK_SUCCESS) return utils::Err(r);
    else return utils::Ok(layout);
}

VulkanResult<utils::None>
allocate_descriptor_sets(
    const VkDevice device,
    const VkDescriptorPool pool,
    const uint32_t count,
    const VkDescriptorSetLayout* layouts,
    VkDescriptorSet* sets
) noexcept {
    const VkDescriptorSetAllocateInfo alloc_info{
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
        .pNext = nullptr,
        .descriptorPool = pool,
        .descriptorSetCount = count,
        .pSetLayouts = layouts,
    };

    VkResult r = vkAllocateDescriptorSets(device, &alloc_info, sets);
    if (r != VK_SUCCESS) return utils::Err(r);
    else return utils::Ok<utils::None>();
}

VulkanResult<VkInstance>
create_instance(const VkApplicationInfo& app_info) noexcept {
    VkInstance instance;
    // Handle extensions
    std::vector<const char*> extensions = get_instance_extensions();

    VkInstanceCreateInfo instance_info{
        .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
        .pNext                   = nullptr,
        .flags                   = 0,
        .pApplicationInfo        = &app_info,
        .enabledLayerCount       = 0,
        .ppEnabledLayerNames     = nullptr,
        .enabledExtensionCount   = static_cast<uint32_t>(extensions.size()),
        .ppEnabledExtensionNames = extensions.data(),
    };

#ifdef _DEBUG
    if (validation_layers_supported()) {
        instance_info.enabledLayerCount   = static_cast<uint32_t>(kValidationLayers.size());
        instance_info.ppEnabledLayerNames = kValidationLayers.data();
    }
#endif
    VkResult r = vkCreateInstance(&instance_info, nullptr, &instance);
    if (r != VK_SUCCESS) return utils::Err(r);
    else return utils::Ok(instance);
}

VulkanResult<SwapchainHandle>
create_swapchain(
    const VkPhysicalDevice physical_device,
    const VkDevice device,
    const VkSurfaceKHR surface,
    const VkSwapchainKHR old_swapchain
) noexcept {
    assert(physical_device && device && surface);

    SwapchainHandle swapchain;
    VkResult result;

    VkSurfaceCapabilitiesKHR caps;
    result = vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physical_device, surface, &caps);
    if (result != VK_SUCCESS) return utils::Err(result);

    const uint32_t min_images = caps.maxImageCount > 0
        ? min(caps.minImageCount + 1, caps.maxImageCount)
        : caps.minImageCount + 1;

    uint32_t num_fmts;
    result = vkGetPhysicalDeviceSurfaceFormatsKHR(physical_device, surface, &num_fmts, nullptr);
    if (result != VK_SUCCESS) return utils::Err(result);

    std::vector<VkSurfaceFormatKHR> fmts(num_fmts);
    result = vkGetPhysicalDeviceSurfaceFormatsKHR(
        physical_device,
        surface,
        &num_fmts,
        fmts.data()
    );
    if (result != VK_SUCCESS) return utils::Err(result);

    uint32_t num_pms;
    result = vkGetPhysicalDeviceSurfacePresentModesKHR(
        physical_device,
        surface,
        &num_pms,
        nullptr
    );
    if (result != VK_SUCCESS) return utils::Err(result);

    std::vector<VkPresentModeKHR> pms(num_pms);
    result = vkGetPhysicalDeviceSurfacePresentModesKHR(
        physical_device,
        surface,
        &num_pms,
        pms.data()
    );
    if (result != VK_SUCCESS) return utils::Err(result);

    swapchain.format = choose_from_list(fmts);
    swapchain.extent = choose_swap_extent(caps);

    const VkSwapchainCreateInfoKHR
    swapchain_info{
        .sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,
        .pNext                 = nullptr,
        .flags                 = 0,
        .surface               = surface,
        .minImageCount         = min_images,
        .imageFormat           = swapchain.format.format,
        .imageColorSpace       = swapchain.format.colorSpace,
        .imageExtent           = swapchain.extent,
        .imageArrayLayers      = 1,
        .imageUsage            = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
        .imageSharingMode      = VK_SHARING_MODE_EXCLUSIVE,
        .queueFamilyIndexCount = 0,
        .pQueueFamilyIndices   = nullptr,
        .preTransform          = caps.currentTransform,
        .compositeAlpha        = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,
        .presentMode           = choose_from_list(pms),
        .clipped               = VK_TRUE,
        .oldSwapchain          = old_swapchain};

    result = vkCreateSwapchainKHR(device, &swapchain_info, nullptr, &swapchain.swapchain);
    if (result != VK_SUCCESS) return utils::Err(result);

    uint32_t n_imgs;
    result = vkGetSwapchainImagesKHR(device, swapchain.swapchain, &n_imgs, nullptr);
    if (result != VK_SUCCESS) return utils::Err(result);
    swapchain.images.resize(n_imgs);
    result = vkGetSwapchainImagesKHR(
        device,
        swapchain.swapchain,
        &n_imgs,
        swapchain.images.data()
    );
    if (result != VK_SUCCESS) return utils::Err(result);

    return utils::Ok(swapchain);
}

VulkanResult<VkImageView>
create_image_view(
    const VkDevice device,
    const VkImage img,
    const VkFormat fmt,
    const VkImageAspectFlags aspect
) noexcept {
    VkImageView view;

    const VkImageViewCreateInfo info{
        .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
        .pNext      = nullptr,
        .flags      = 0,
        .image      = img,
        .viewType   = VK_IMAGE_VIEW_TYPE_2D,
        .format     = fmt,
        .components = {
            VK_COMPONENT_SWIZZLE_IDENTITY,
            VK_COMPONENT_SWIZZLE_IDENTITY,
            VK_COMPONENT_SWIZZLE_IDENTITY,
            VK_COMPONENT_SWIZZLE_IDENTITY
        },
        .subresourceRange = {aspect, 0, 1, 0, 1}
    };

    VkResult r = vkCreateImageView(device, &info, nullptr, &view);

    if (r == VK_SUCCESS) return utils::Ok(view);
    else return utils::Err(r);
}

VulkanResult<VkCommandPool>
create_command_pool(const VkDevice device, const uint32_t queue_family_index) noexcept {
    const VkCommandPoolCreateInfo pool_info{
        .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
        .pNext            = nullptr,
        .flags            = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT,
        .queueFamilyIndex = queue_family_index,
    };

    VkCommandPool pool;
    VkResult r = vkCreateCommandPool(device, &pool_info, nullptr, &pool);
    if (r != VK_SUCCESS) return utils::Err(r);
    else return utils::Ok(pool);
}

VulkanResult<VkDescriptorPool>
create_descriptor_pool(
    const VkDevice device,
    const VkDescriptorType type,
    const uint32_t n_descriptors
) noexcept {
    VkDescriptorPool pool;

    const VkDescriptorPoolSize size{
        .type            = type,
        .descriptorCount = n_descriptors
    };
    const VkDescriptorPoolCreateInfo create_info{
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
        .pNext         = nullptr,
        .flags         = 0,
        .maxSets       = n_descriptors,
        .poolSizeCount = 1,
        .pPoolSizes    = &size,
    };

    VkResult r = vkCreateDescriptorPool(device, &create_info, nullptr, &pool);
    if (r != VK_SUCCESS) return utils::Err(r);
    else return utils::Ok(pool);
}

VulkanResult<VkDescriptorSetLayout>
create_descriptor_set_layout(const VkDevice device) noexcept {
    VkDescriptorSetLayout set_layout;

    constexpr VkDescriptorSetLayoutBinding ubo_binding{
        .binding            = 0,
        .descriptorType     = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
        .descriptorCount    = 1,
        .stageFlags         = VK_SHADER_STAGE_VERTEX_BIT,
        .pImmutableSamplers = nullptr,
    };
    const VkDescriptorSetLayoutCreateInfo create_info{
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
        .pNext        = nullptr,
        .flags        = 0,
        .bindingCount = 1,
        .pBindings    = &ubo_binding,
    };

    VkResult r = vkCreateDescriptorSetLayout(device, &create_info, nullptr, &set_layout);
    if (r != VK_SUCCESS) return utils::Err(r);
    else return utils::Ok(set_layout);
}

VulkanResult<VkPipelineLayout>
create_pipeline_layout(
    const VkDevice device,
    const uint32_t n_set_layouts,
    const VkDescriptorSetLayout* layouts,
    const uint32_t n_push_constant_ranges,
    const VkPushConstantRange* push_constant_ranges
) noexcept {
    VkPipelineLayout layout;

    const VkPipelineLayoutCreateInfo info{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .pNext                  = nullptr,
        .flags                  = 0,
        .setLayoutCount         = n_set_layouts,
        .pSetLayouts            = layouts,
        .pushConstantRangeCount = n_push_constant_ranges,
        .pPushConstantRanges    = push_constant_ranges,
    };

    VkResult r = vkCreatePipelineLayout(device, &info, nullptr, &layout);
    if (r != VK_SUCCESS) return utils::Err(r);
    return utils::Ok(layout);
}

VulkanResult<PipelineHandle>
create_graphics_pipeline(const VkDevice device, const GraphicsPipelineConfig& config) noexcept {
    assert(device);
    assert(config.depth_format
        && config.swapchain_format
        && config.layout
        && config.shader_module);

    constexpr VkPipelineInputAssemblyStateCreateInfo
    assembly_info{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
        .pNext                  = nullptr,
        .flags                  = 0,
        .topology               = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,
        .primitiveRestartEnable = VK_FALSE,
    };
    static constexpr VkPipelineColorBlendAttachmentState
    color_blend_attach{
        .blendEnable         = VK_FALSE,
        .srcColorBlendFactor = {},
        .dstColorBlendFactor = {},
        .colorBlendOp        = VK_BLEND_OP_ZERO_EXT,
        .srcAlphaBlendFactor = {},
        .dstAlphaBlendFactor = {},
        .alphaBlendOp        = VK_BLEND_OP_ZERO_EXT,
        .colorWriteMask =
            VK_COLOR_COMPONENT_R_BIT
            | VK_COLOR_COMPONENT_G_BIT
            | VK_COLOR_COMPONENT_B_BIT
            | VK_COLOR_COMPONENT_A_BIT,
    };
    constexpr VkPipelineColorBlendStateCreateInfo
    color_blend_info{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
        .pNext           = nullptr,
        .flags           = 0,
        .logicOpEnable   = VK_FALSE,
        .logicOp         = VK_LOGIC_OP_COPY,
        .attachmentCount = 1,
        .pAttachments    = &color_blend_attach,
        .blendConstants  = {0.0f},
    };
    constexpr VkPipelineDepthStencilStateCreateInfo
    depth_stencil_info{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO,
        .pNext                 = nullptr,
        .flags                 = 0,
        .depthTestEnable       = VK_TRUE,
        .depthWriteEnable      = VK_TRUE,
        .depthCompareOp        = VK_COMPARE_OP_LESS,
        .depthBoundsTestEnable = VK_FALSE,
        .stencilTestEnable     = VK_FALSE,
        .front                 = {},
        .back                  = {},
        .minDepthBounds        = 0,
        .maxDepthBounds        = 0,
    };
    static constexpr VkDynamicState
    dynamic_states[] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};

    constexpr VkPipelineDynamicStateCreateInfo
    dyn_state_info{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,
        .pNext             = nullptr,
        .flags             = 0,
        .dynamicStateCount = sizeof(dynamic_states) / sizeof(VkDynamicState),
        .pDynamicStates    = dynamic_states,
    };
    constexpr VkPipelineMultisampleStateCreateInfo
    multisample_info{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
        .pNext                 = nullptr,
        .flags                 = 0,
        .rasterizationSamples  = VK_SAMPLE_COUNT_1_BIT,
        .sampleShadingEnable   = VK_FALSE,
        .minSampleShading      = 0,
        .pSampleMask           = nullptr,
        .alphaToCoverageEnable = VK_FALSE,
        .alphaToOneEnable      = VK_FALSE,
    };
    constexpr VkPipelineRasterizationStateCreateInfo
    rasterizer_info{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
        .pNext                   = nullptr,
        .flags                   = 0,
        .depthClampEnable        = VK_FALSE,
        .rasterizerDiscardEnable = VK_FALSE,
        .polygonMode             = VK_POLYGON_MODE_FILL,
        .cullMode                = VK_CULL_MODE_BACK_BIT,
        .frontFace               = VK_FRONT_FACE_COUNTER_CLOCKWISE,
        .depthBiasEnable         = VK_FALSE,
        .depthBiasConstantFactor = 0,
        .depthBiasClamp          = 0,
        .depthBiasSlopeFactor    = 0,
        .lineWidth               = 1.0f,
    };
    const VkPipelineRenderingCreateInfo
    rendering_info{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO,
        .pNext                   = nullptr,
        .viewMask                = {},
        .colorAttachmentCount    = 1,
        .pColorAttachmentFormats = &config.swapchain_format,
        .depthAttachmentFormat   = config.depth_format,
        .stencilAttachmentFormat = {},
    };
    const VkPipelineShaderStageCreateInfo
    stage_info[2] = {
        {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
            .pNext               = nullptr,
            .flags               = 0,
            .stage               = VK_SHADER_STAGE_VERTEX_BIT,
            .module              = config.shader_module,
            .pName               = "vertMain",
            .pSpecializationInfo = nullptr,
        },
        {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
            .pNext               = nullptr,
            .flags               = 0,
            .stage               = VK_SHADER_STAGE_FRAGMENT_BIT,
            .module              = config.shader_module,
            .pName               = "fragMain",
            .pSpecializationInfo = nullptr,
        },
    };

    const auto binding_description = utils::Vertex::get_binding_description();
    const auto attribute_descriptions = utils::Vertex::get_attribute_description();

    const VkPipelineVertexInputStateCreateInfo
    vertex_input_info{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
        .pNext                           = nullptr,
        .flags                           = 0,
        .vertexBindingDescriptionCount   = 1,
        .pVertexBindingDescriptions      = &binding_description,
        .vertexAttributeDescriptionCount = attribute_descriptions.size(),
        .pVertexAttributeDescriptions    = attribute_descriptions.data(),
    };
    const VkPipelineViewportStateCreateInfo
    viewport_info{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
        .pNext         = nullptr,
        .flags         = 0,
        .viewportCount = 1,
        .pViewports    = &config.viewport,
        .scissorCount  = 1,
        .pScissors     = &config.scissor,
    };

    const VkGraphicsPipelineCreateInfo
    pipeline_info{
        .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
        .pNext               = &rendering_info,
        .flags               = 0,
        .stageCount          = std::size(stage_info),
        .pStages             = stage_info,
        .pVertexInputState   = &vertex_input_info,
        .pInputAssemblyState = &assembly_info,
        .pTessellationState  = nullptr,
        .pViewportState      = &viewport_info,
        .pRasterizationState = &rasterizer_info,
        .pMultisampleState   = &multisample_info,
        .pDepthStencilState  = &depth_stencil_info,
        .pColorBlendState    = &color_blend_info,
        .pDynamicState       = &dyn_state_info,
        .layout              = config.layout,
        .renderPass          = nullptr,
        .subpass             = {},
        .basePipelineHandle  = nullptr,
        .basePipelineIndex   = -1,
    };

    VkPipeline pipeline;
    VkResult r = vkCreateGraphicsPipelines(device, nullptr, 1, &pipeline_info, nullptr, &pipeline);
    if (r != VK_SUCCESS) return utils::Err(r);

    PipelineHandle handle{config.shader_module, config.layout, pipeline};
    return utils::Ok(handle);
}

VulkanResult<VkPipeline>
create_ray_tracing_pipeline(
    const VkDevice device,
    const RayTracingPipelineConfig& config
) noexcept {
    assert(device);
    assert(config.rgen_module
        && config.rgen_name
        && config.triangle_rchit_module
        && config.triangle_rchit_name
        && config.rmiss_module
        && config.rmiss_name
        && config.layout);

    const VkPipelineShaderStageCreateInfo
    stages[3] = {
        VkPipelineShaderStageCreateInfo {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
            .pNext               = nullptr,
            .flags               = 0,
            .stage               = VK_SHADER_STAGE_RAYGEN_BIT_KHR,
            .module              = config.rgen_module,
            .pName               = config.rgen_name,
            .pSpecializationInfo = nullptr,
        },
        VkPipelineShaderStageCreateInfo {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
            .pNext               = nullptr,
            .flags               = 0,
            .stage               = VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR,
            .module              = config.triangle_rchit_module,
            .pName               = config.triangle_rchit_name,
            .pSpecializationInfo = nullptr,
        },
        VkPipelineShaderStageCreateInfo {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
            .pNext               = nullptr,
            .flags               = 0,
            .stage               = VK_SHADER_STAGE_MISS_BIT_KHR,
            .module              = config.rmiss_module,
            .pName               = config.rmiss_name,
            .pSpecializationInfo = nullptr,
        },
    };

    constexpr VkRayTracingShaderGroupCreateInfoKHR
    group_infos[] = {
        VkRayTracingShaderGroupCreateInfoKHR{
            .sType = VK_STRUCTURE_TYPE_RAY_TRACING_SHADER_GROUP_CREATE_INFO_KHR,
            .pNext = nullptr,
            .type = VK_RAY_TRACING_SHADER_GROUP_TYPE_GENERAL_KHR,
            .generalShader                   = 0,  // stages[0], rgenMain
            .closestHitShader                = VK_SHADER_UNUSED_KHR,
            .anyHitShader                    = VK_SHADER_UNUSED_KHR,
            .intersectionShader              = VK_SHADER_UNUSED_KHR,
            .pShaderGroupCaptureReplayHandle = nullptr,
        },
        VkRayTracingShaderGroupCreateInfoKHR{
            .sType = VK_STRUCTURE_TYPE_RAY_TRACING_SHADER_GROUP_CREATE_INFO_KHR,
            .pNext = nullptr,
            .type  = VK_RAY_TRACING_SHADER_GROUP_TYPE_GENERAL_KHR,
            .generalShader                   = 2,  // rmissMain in stages[]
            .closestHitShader                = VK_SHADER_UNUSED_KHR,
            .anyHitShader                    = VK_SHADER_UNUSED_KHR,
            .intersectionShader              = VK_SHADER_UNUSED_KHR,
            .pShaderGroupCaptureReplayHandle = nullptr,
        },
        VkRayTracingShaderGroupCreateInfoKHR{
            .sType = VK_STRUCTURE_TYPE_RAY_TRACING_SHADER_GROUP_CREATE_INFO_KHR,
            .pNext = nullptr,
            .type  = VK_RAY_TRACING_SHADER_GROUP_TYPE_TRIANGLES_HIT_GROUP_KHR,
            .generalShader                   = VK_SHADER_UNUSED_KHR,
            .closestHitShader                = 1,
            .anyHitShader                    = VK_SHADER_UNUSED_KHR,
            .intersectionShader              = VK_SHADER_UNUSED_KHR,
            .pShaderGroupCaptureReplayHandle = nullptr,
        }
    };

    const VkRayTracingPipelineCreateInfoKHR
    create_info {
        .sType = VK_STRUCTURE_TYPE_RAY_TRACING_PIPELINE_CREATE_INFO_KHR,
        .pNext                        = nullptr,
        .flags                        = 0,
        .stageCount                   = std::size(stages),
        .pStages                      = stages,
        .groupCount                   = std::size(group_infos),
        .pGroups                      = group_infos,
        .maxPipelineRayRecursionDepth = 1,
        .pLibraryInfo                 = nullptr,
        .pLibraryInterface            = nullptr,
        .pDynamicState                = nullptr,
        .layout                       = config.layout,
        .basePipelineHandle           = nullptr,
        .basePipelineIndex            = -1
    };

    VkPipeline pipeline;
    VkResult r = vkCreateRayTracingPipelinesKHR(
        device,
        nullptr,
        nullptr,
        1,
        &create_info,
        nullptr,
        &pipeline
    );
    if (r != VK_SUCCESS) return utils::Err(r);

    return utils::Ok(pipeline);
}

VulkanResult<VkSemaphore>
create_semaphore(const VkDevice device) noexcept {
    assert(device != nullptr);

    constexpr VkSemaphoreCreateInfo sem_info{
        .sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO,
        .pNext = nullptr,
        .flags = 0,
    };

    VkSemaphore semaphore;
    VkResult r = vkCreateSemaphore(device, &sem_info, nullptr, &semaphore);
    if (r != VK_SUCCESS) return utils::Err(r);
    else return utils::Ok(semaphore);
}

template<class _Int>
VulkanResult<VkShaderModule>
create_shader_module(
    const VkDevice device,
    const std::vector<_Int>& code
) noexcept requires(std::is_integral_v<_Int>) {
    assert(device != nullptr);
    assert(code.size() > 0);
    VkShaderModule mod;

    const VkShaderModuleCreateInfo module_info{
        .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
        .pNext    = nullptr,
        .flags    = 0,
        .codeSize = code.size() * sizeof(_Int),
        .pCode    = reinterpret_cast<const uint32_t*>(code.data()),
    };

    VkResult r = vkCreateShaderModule(device, &module_info, nullptr, &mod);
    if (r != VK_SUCCESS) return utils::Err(r);
    else return utils::Ok(mod);
}

VulkanResult<BufferHandle>
create_buffer(
    const VkPhysicalDevice physical_device,
    const VkDevice device,
    const VkDeviceSize size,
    const VkMemoryPropertyFlags props,
    const VkBufferUsageFlags usage
) noexcept {
    assert(physical_device && device);
    assert(size > 0);

    VkResult r;
    BufferHandle buf;
    VkMemoryRequirements mem_req;
    VkPhysicalDeviceMemoryProperties pd_mem_props;

    const VkBufferCreateInfo info{
        .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
        .pNext                 = nullptr,
        .flags                 = 0,
        .size                  = size,
        .usage                 = usage,
        .sharingMode           = VK_SHARING_MODE_EXCLUSIVE,
        .queueFamilyIndexCount = 0,
        .pQueueFamilyIndices   = nullptr,
    };

    r = vkCreateBuffer(device, &info, nullptr, &buf.buffer);
    if (r != VK_SUCCESS) return utils::Err(r);

    vkGetBufferMemoryRequirements(device, buf.buffer, &mem_req);
    vkGetPhysicalDeviceMemoryProperties(physical_device, &pd_mem_props);

    uint32_t memory_type_idx = UINT32_MAX;
    for (uint32_t i = 0; i < pd_mem_props.memoryTypeCount; i++) {
        if ((mem_req.memoryTypeBits & (1 << i))
            && (pd_mem_props.memoryTypes[i].propertyFlags & props) == props
        ) {
            memory_type_idx = i;
            break;
        }
    }

    const VkMemoryAllocateInfo alloc_info{
        .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
        .pNext           = nullptr,
        .allocationSize  = mem_req.size,
        .memoryTypeIndex = memory_type_idx,
    };
    r = vkAllocateMemory(device, &alloc_info, nullptr, &buf.memory);
    if (r != VK_SUCCESS) return utils::Err(r);

    buf.offset = 0;

    r = vkBindBufferMemory(device, buf.buffer, buf.memory, buf.offset);
    if (r != VK_SUCCESS) return utils::Err(r);

    return utils::Ok(buf);
}

VulkanResult<VkImage>
create_image(
    const VkDevice device,
    const uint32_t queue_family_index,
    const VkFormat format,
    const VkExtent2D extent
) noexcept {
    VkImage img;

    const VkImageCreateInfo img_info{
        .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
        .pNext                 = nullptr,
        .flags                 = 0,
        .imageType             = VK_IMAGE_TYPE_2D,
        .format                = format,
        .extent                = {extent.width, extent.height, 1},
        .mipLevels             = 1,
        .arrayLayers           = 1,
        .samples               = VK_SAMPLE_COUNT_1_BIT,
        .tiling                = VK_IMAGE_TILING_OPTIMAL,
        .usage                 = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT,
        .sharingMode           = VK_SHARING_MODE_EXCLUSIVE,
        .queueFamilyIndexCount = 1,
        .pQueueFamilyIndices   = &queue_family_index,
        .initialLayout         = VK_IMAGE_LAYOUT_UNDEFINED,
    };
    VkResult r = vkCreateImage(device, &img_info, nullptr, &img);
    if (r != VK_SUCCESS) return utils::Err(r);
    else return utils::Ok(img);
}

VulkanResult<std::vector<VkCommandBuffer>>
create_command_buffers(
    const VkDevice device,
    const VkCommandPool command_pool,
    const VkCommandBufferLevel level,
    const uint32_t n_buffers
) noexcept {
    assert(device && command_pool);
    assert(n_buffers > 0);

    VkResult r;
    std::vector<VkCommandBuffer> buffers(n_buffers);
    const VkCommandBufferAllocateInfo alloc_info{
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
        .pNext              = nullptr,
        .commandPool        = command_pool,
        .level              = level,
        .commandBufferCount = static_cast<uint32_t>(buffers.size()),
    };

    r = vkAllocateCommandBuffers(device, &alloc_info, buffers.data());
    if (r != VK_SUCCESS) return utils::Err(r);
    else return utils::Ok(std::move(buffers));
}

VulkanResult<VkFence>
create_fence(const VkDevice device) noexcept {
    constexpr VkFenceCreateInfo fence_info{
        .sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO,
        .pNext = nullptr,
        .flags = VK_FENCE_CREATE_SIGNALED_BIT,
    };

    VkFence fence;
    VkResult r = vkCreateFence(device, &fence_info, nullptr, &fence);
    if (r != VK_SUCCESS) return utils::Err(r);
    else return utils::Ok(fence);
}
}  // namespace graphics
