/*
 * This file is part of the Vulkan Rendering Engine.
 *
 * Developed for Animalliketree's game engine.
 * 
 * This program uses the MIT license; see the LICENSE file at the root
 * directory of this repository for more details.
 */

#include <cassert>

#include <algorithm>
#include <cstdint>
#include <vector>

#include "../../src/graphics/vulkan_renderer.hpp"
#include "../../src/utils/read_file.hpp"
#include "../../src/utils/string.hpp"

namespace {
constexpr uint32_t WINDOW_WIDTH = 800;
constexpr uint32_t WINDOW_HEIGHT = 600;

const utils::string::IStringPool::SID sid_kShaderFile = utils::string::IStringPool::get()
    .intern("/home/arboivin/alix-baque/maison/projets/voxel-engine/appdata/graphics.spv");

VkExtent2D choose_swap_extent(const VkSurfaceCapabilitiesKHR cap) noexcept {
#ifdef _DEBUG
    printf("Calling function chooseSwapExtent(cap)\n");
#endif
    if (cap.currentExtent.width != UINT32_MAX)
        return cap.currentExtent;
    else return {
        std::clamp<uint32_t>(WINDOW_WIDTH, cap.minImageExtent.width,
                            cap.maxImageExtent.width),
        std::clamp<uint32_t>(WINDOW_HEIGHT, cap.minImageExtent.height,
                            cap.maxImageExtent.height)
    };
}

VkSurfaceFormatKHR choose_from_list(
    const std::vector<VkSurfaceFormatKHR> fmts
) noexcept {
#ifdef _DEBUG
    printf("Calling function chooseFromList(fmts)\n");
    assert(fmts.size() > 0);
#endif
    const VkFormat kDesiredFmt = VK_FORMAT_B8G8R8A8_SRGB;
    for (VkSurfaceFormatKHR format : fmts) {
        if (format.format == kDesiredFmt) return format;
    }

    return fmts[0];
}

VkPresentModeKHR choose_from_list(
    const std::vector<VkPresentModeKHR> modes
) noexcept {
#ifdef _DEBUG
    printf("Calling function chooseFromList(modes)\n");
#endif
    assert(modes.size() > 0);

    const VkPresentModeKHR kDesiredMode = VK_PRESENT_MODE_MAILBOX_KHR;
    for (VkPresentModeKHR mode : modes) {
        if (mode == kDesiredMode) return mode;
    }

    return VK_PRESENT_MODE_FIFO_KHR;
}
}  // namespace

namespace graphics::vk_renderer {
VkImageView VulkanRenderer::create_image_view(
    const VkImage& img,
    const VkFormat fmt,
    const VkImageAspectFlags aspect
) noexcept {
#ifdef _DEBUG
    printf("Calling method VulkanRenderer::createImageView(img, fmt, aspect)\n");
#endif
    VkImageView view;

    const VkImageViewCreateInfo info{
        .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
        .pNext = nullptr,
        .flags = 0,
        .image = img,
        .viewType = VK_IMAGE_VIEW_TYPE_2D,
        .format = fmt,
        .components = {
            VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY,
            VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY
        },
        .subresourceRange = {aspect, 0, 1, 0, 1}
    };
#ifdef _DEBUG
    assert(vkCreateImageView(context_.device_, &info, nullptr, &view) == VK_SUCCESS);
#else
    vkCreateImageView(context_.device_, &info, nullptr, &view);
#endif
    return view;
}

void VulkanRenderer::create_image_views() noexcept {
#ifdef _DEBUG
    printf("Calling method VulkanRenderer::createImageViews()\n");
#endif
    for (VkImageView view : swapchain_.image_views)
        vkDestroyImageView(context_.device_, view, nullptr);
    swapchain_.image_views.clear();

    for (VkImage img : swapchain_.images) {
        swapchain_.image_views.push_back(create_image_view(img,
                swapchain_.format.format, VK_IMAGE_ASPECT_COLOR_BIT));
    }

    assert(swapchain_.image_views.size() == swapchain_.images.size());
}

void VulkanRenderer::create_swapchain(VkSwapchainKHR old_swapchain) noexcept {
#ifdef _DEBUG
    printf("Calling method VulkanRenderer::createSwapchain(old_swapchain)\n");
    assert(surface_ != nullptr);

    VkSurfaceCapabilitiesKHR caps;
    assert(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(context_.physical_device_, surface_, &caps)
        == VK_SUCCESS);

    uint32_t num_fmts;
    assert(vkGetPhysicalDeviceSurfaceFormatsKHR(
        context_.physical_device_,
        surface_,
        &num_fmts,
        nullptr
    ) == VK_SUCCESS);
    std::vector<VkSurfaceFormatKHR> fmts(num_fmts);
    assert(vkGetPhysicalDeviceSurfaceFormatsKHR(
        context_.physical_device_,
        surface_,
        &num_fmts,
        fmts.data()
    ) == VK_SUCCESS);

    uint32_t num_pms;
    assert(vkGetPhysicalDeviceSurfacePresentModesKHR(
        context_.physical_device_,
        surface_,
        &num_pms,
        nullptr
    ) == VK_SUCCESS);
    std::vector<VkPresentModeKHR> pms(num_pms);
    assert(vkGetPhysicalDeviceSurfacePresentModesKHR(
        context_.physical_device_,
        surface_,
        &num_pms,
        pms.data()
    ) == VK_SUCCESS);
#else
    VkSurfaceCapabilitiesKHR caps;
    vkGetPhysicalDeviceSurfaceCapabilitiesKHR(context_.physical_device_, surface_, &caps);

    uint32_t num_fmts;
    vkGetPhysicalDeviceSurfaceFormatsKHR(context_.physical_device_, surface_, &num_fmts, nullptr);
    std::vector<VkSurfaceFormatKHR> fmts(num_fmts);
    vkGetPhysicalDeviceSurfaceFormatsKHR(
        context_.physical_device_,
        surface_,
        &num_fmts,
        fmts.data()
    );

    uint32_t num_pms;
    vkGetPhysicalDeviceSurfacePresentModesKHR(
        context_.physical_device_,
        surface_, &num_pms,
        nullptr
    );
    std::vector<VkPresentModeKHR> pms(num_pms);
    vkGetPhysicalDeviceSurfacePresentModesKHR(
        context_.physical_device_,
        surface_,
        &num_pms,
        pms.data()
    );
#endif
    const uint32_t min_images = caps.maxImageCount > 0
        ? std::min(caps.minImageCount + 1, caps.maxImageCount)
        : caps.minImageCount + 1;

    const VkSurfaceFormatKHR format = choose_from_list(fmts);

    const VkSwapchainCreateInfoKHR swapchain_info{
        .sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,
        .pNext = nullptr,
        .flags = 0,
        .surface = surface_,
        .minImageCount = min_images,
        .imageFormat = format.format,
        .imageColorSpace = format.colorSpace,
        .imageExtent = choose_swap_extent(caps),
        .imageArrayLayers = 1,
        .imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
        .imageSharingMode = VK_SHARING_MODE_EXCLUSIVE,
        .queueFamilyIndexCount = 0,
        .pQueueFamilyIndices = nullptr,
        .preTransform = caps.currentTransform,
        .compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,
        .presentMode = choose_from_list(pms),
        .clipped = VK_TRUE,
        .oldSwapchain = old_swapchain};

#ifdef _DEBUG
    assert(vkCreateSwapchainKHR(
        context_.device_,
        &swapchain_info,
        nullptr,
        &swapchain_.swapchain
    ) == VK_SUCCESS);

    uint32_t num_imgs;
    assert(vkGetSwapchainImagesKHR(
        context_.device_,
        swapchain_.swapchain,
        &num_imgs,
        nullptr
    ) == VK_SUCCESS);
    swapchain_.images.resize(num_imgs);
    assert(vkGetSwapchainImagesKHR(
        context_.device_,
        swapchain_.swapchain,
        &num_imgs,
        swapchain_.images.data()
    ) == VK_SUCCESS);
#else
    vkCreateSwapchainKHR(context_.device_, &swapchain_info, nullptr, &swapchain_.swapchain);

    uint32_t num_imgs;
    vkGetSwapchainImagesKHR(context_.device_, swapchain_.swapchain, &num_imgs, nullptr);
    swapchain_.images.resize(num_imgs);
    vkGetSwapchainImagesKHR(context_.device_, swapchain_.swapchain, &num_imgs,
                            swapchain_.images.data());
#endif

    vkDestroySwapchainKHR(context_.device_, old_swapchain, nullptr);

    swapchain_.extent = swapchain_info.imageExtent;
    swapchain_.format = format;
}

void VulkanRenderer::create_descriptor_pool() noexcept {
#ifdef _DEBUG
    printf("Calling method VulkanRenderer::createDescriptorPool()\n");
#endif
    const VkDescriptorPoolSize size{
        .type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
        .descriptorCount = kMaxFramesInFlight
    };
    const VkDescriptorPoolCreateInfo create_info{
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
        .pNext = nullptr,
        .flags = 0,
        .maxSets = kMaxFramesInFlight,
        .poolSizeCount = 1,
        .pPoolSizes = &size,
    };

#ifdef _DEBUG
    assert(vkCreateDescriptorPool(context_.device_, &create_info, nullptr, &descriptor_pool_)
        == VK_SUCCESS);
#else
    vkCreateDescriptorPool(context_.device_, &create_info, nullptr, &descriptor_pool_);
#endif
}

void VulkanRenderer::create_descriptor_set_layout() noexcept {
#ifdef _DEBUG
    printf("Calling method VulkanRenderer::createDescriptorSetLayout()\n");
#endif
    constexpr VkDescriptorSetLayoutBinding ubo_binding{
        .binding = 0,
        .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
        .descriptorCount = 1,
        .stageFlags = VK_SHADER_STAGE_VERTEX_BIT,
        .pImmutableSamplers = nullptr,
    };
    const VkDescriptorSetLayoutCreateInfo create_info{
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
        .pNext = nullptr,
        .flags = 0,
        .bindingCount = 1,
        .pBindings = &ubo_binding,
    };

#ifdef _DEBUG
    assert(vkCreateDescriptorSetLayout(
        context_.device_,
        &create_info,
        nullptr,
        &descriptor_set_layout_
    ) == VK_SUCCESS);
#else
    vkCreateDescriptorSetLayout(context_.device_, &create_info, nullptr, &descriptor_set_layout_);
#endif
}

void VulkanRenderer::create_descriptor_sets() noexcept {
#ifdef _DEBUG
    assert(descriptor_pool_ != nullptr);
    assert(uniform_buffers_.size() == kMaxFramesInFlight);
#endif
    std::vector<VkDescriptorSetLayout> layouts(kMaxFramesInFlight, descriptor_set_layout_);

    const VkDescriptorSetAllocateInfo alloc_info{
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
        .pNext = nullptr,
        .descriptorPool = descriptor_pool_,
        .descriptorSetCount = kMaxFramesInFlight,
        .pSetLayouts = layouts.data(),
    };
    descriptor_sets_.resize(kMaxFramesInFlight);
#ifdef _DEBUG
    assert(vkAllocateDescriptorSets(context_.device_, &alloc_info, descriptor_sets_.data())
        == VK_SUCCESS);
#else
    vkAllocateDescriptorSets(context_.device_, &alloc_info, descriptor_sets_.data());
#endif

    for (uint32_t i = 0; i < kMaxFramesInFlight; i++) {
        const VkDescriptorBufferInfo buf_info{
            .buffer = uniform_buffers_[i].buffer,
            .offset = 0,
            .range = VK_WHOLE_SIZE,
        };
        const VkWriteDescriptorSet write_info{
            .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
            .pNext = nullptr,
            .dstSet = descriptor_sets_[i],
            .dstBinding = 0,
            .dstArrayElement = 0,
            .descriptorCount = 1,
            .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
            .pImageInfo = nullptr,
            .pBufferInfo = &buf_info,
            .pTexelBufferView = nullptr,
        };

        vkUpdateDescriptorSets(context_.device_, 1, &write_info, 0, nullptr);
    }

    assert(descriptor_sets_.size() == kMaxFramesInFlight);
}

VkShaderModule VulkanRenderer::create_shader_module(const std::vector<uint8_t>& code) noexcept {
#ifdef _DEBUG
    printf("Calling method VulkanRenderer::createShaderModule\n");
#endif
    VkShaderModule mod;

    const VkShaderModuleCreateInfo module_info{
        .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
        .pNext = nullptr,
        .flags = 0,
        .codeSize = code.size() * sizeof(char),
        .pCode = reinterpret_cast<const uint32_t*>(code.data()),
    };
#ifdef _DEBUG
    assert(vkCreateShaderModule(context_.device_, &module_info, nullptr, &mod)
        == VK_SUCCESS);
#else
    vkCreateShaderModule(context_.device_, &module_info, nullptr, &mod);
#endif
    return mod;
}

VkPipelineLayout VulkanRenderer::create_graphics_pipeline_layout() noexcept {
#ifdef _DEBUG
    printf("Calling method VulkanRenderer::createGraphicsPipelineLayout()\n");
#endif
    VkPipelineLayout layout;

    const VkPipelineLayoutCreateInfo layout_info{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .pNext = nullptr,
        .flags = 0,
        .setLayoutCount = 1,
        .pSetLayouts = &descriptor_set_layout_,
        .pushConstantRangeCount = 0,
        .pPushConstantRanges = nullptr,
    };
#ifdef _DEBUG
    assert(vkCreatePipelineLayout(context_.device_, &layout_info, nullptr, &layout)
        == VK_SUCCESS);
#else
    vkCreatePipelineLayout(context_.device_, &layout_info, nullptr, &layout);
#endif
    return layout;
}

void VulkanRenderer::create_graphics_pipeline() noexcept {
#ifdef _DEBUG
    printf("Calling method VulkanRenderer::createGraphicsPipeline()\n");
#endif
    const std::vector<uint8_t> code =
        read_file(utils::string::IStringPool::get().find(sid_kShaderFile));
    const VkShaderModule shader_module = create_shader_module(code);

    const auto binding_description = Vertex::get_binding_description();
    const auto attribute_descriptions = Vertex::get_attribute_description();
    const VkViewport viewport{
        0.0f,
        0.0f,
        static_cast<float>(swapchain_.extent.width),
        static_cast<float>(swapchain_.extent.height),
        0.0f,
        1.0f,
    };
    const VkRect2D scissor{{0, 0}, swapchain_.extent};

    std::vector<VkPipelineShaderStageCreateInfo> stage_info;
    stage_info.push_back({
        .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
        .pNext = nullptr, .flags = 0,
        .stage = VK_SHADER_STAGE_VERTEX_BIT,
        .module = shader_module, .pName = "vertMain",
        .pSpecializationInfo = nullptr,
    });
    stage_info.push_back({
        .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
        .pNext = nullptr, .flags = 0,
        .stage = VK_SHADER_STAGE_FRAGMENT_BIT,
        .module = shader_module, .pName = "fragMain",
        .pSpecializationInfo = nullptr,
    });
    const VkPipelineVertexInputStateCreateInfo vertex_input_info{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
        .pNext = nullptr,
        .flags = 0,
        .vertexBindingDescriptionCount = 1,
        .pVertexBindingDescriptions = &binding_description,
        .vertexAttributeDescriptionCount = attribute_descriptions.size(),
        .pVertexAttributeDescriptions = attribute_descriptions.data(),
    };
    constexpr VkPipelineInputAssemblyStateCreateInfo assembly_info{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
        .pNext = nullptr, .flags = 0,
        .topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,
        .primitiveRestartEnable = VK_FALSE,
    };
    const std::vector<VkDynamicState> dynamic_states = {
        VK_DYNAMIC_STATE_VIEWPORT,
        VK_DYNAMIC_STATE_SCISSOR,
    };
    const VkPipelineDynamicStateCreateInfo dyn_state_info{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,
        .pNext = nullptr, .flags = 0,
        .dynamicStateCount = static_cast<uint32_t>(dynamic_states.size()),
        .pDynamicStates = dynamic_states.data(),
    };
    const VkPipelineViewportStateCreateInfo viewport_info{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
        .pNext = nullptr, .flags = 0,
        .viewportCount = 1, .pViewports = &viewport,
        .scissorCount = 1, .pScissors = &scissor,
    };
    constexpr VkPipelineRasterizationStateCreateInfo rasterizer_info{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
        .pNext = nullptr, .flags = 0,
        .depthClampEnable = VK_FALSE,
        .rasterizerDiscardEnable = VK_FALSE,
        .polygonMode = VK_POLYGON_MODE_FILL,
        .cullMode = VK_CULL_MODE_BACK_BIT,
        .frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE,
        .depthBiasEnable = VK_FALSE,
        .depthBiasConstantFactor = 0,
        .depthBiasClamp = 0,
        .depthBiasSlopeFactor = 0,
        .lineWidth = 1.0f,
    };
    constexpr VkPipelineMultisampleStateCreateInfo multisample_info{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
        .pNext = nullptr, .flags = 0,
        .rasterizationSamples = VK_SAMPLE_COUNT_1_BIT,
        .sampleShadingEnable = VK_FALSE,
        .minSampleShading = 0,
        .pSampleMask = nullptr,
        .alphaToCoverageEnable = VK_FALSE,
        .alphaToOneEnable = VK_FALSE,
    };
    constexpr VkPipelineColorBlendAttachmentState color_blend_attach{
        .blendEnable = VK_FALSE,
        .srcColorBlendFactor = {},
        .dstColorBlendFactor = {},
        .colorBlendOp = VK_BLEND_OP_ZERO_EXT,
        .srcAlphaBlendFactor = {},
        .dstAlphaBlendFactor = {},
        .alphaBlendOp = VK_BLEND_OP_ZERO_EXT,
        .colorWriteMask =
            VK_COLOR_COMPONENT_R_BIT
            | VK_COLOR_COMPONENT_G_BIT
            | VK_COLOR_COMPONENT_B_BIT
            | VK_COLOR_COMPONENT_A_BIT,
    };
    const VkPipelineColorBlendStateCreateInfo color_blend_info{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
        .pNext = nullptr, .flags = 0,
        .logicOpEnable = VK_FALSE,
        .logicOp = VK_LOGIC_OP_COPY,
        .attachmentCount = 1,
        .pAttachments = &color_blend_attach,
        .blendConstants = {0.0f},
    };
    constexpr VkPipelineDepthStencilStateCreateInfo depth_stencil_info{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO,
        .pNext = nullptr, .flags = 0,
        .depthTestEnable = VK_TRUE,
        .depthWriteEnable = VK_TRUE,
        .depthCompareOp = VK_COMPARE_OP_LESS,
        .depthBoundsTestEnable = VK_FALSE,
        .stencilTestEnable = VK_FALSE,
        .front = {}, .back = {},
        .minDepthBounds = 0,
        .maxDepthBounds = 0,
    };
    const VkPipelineRenderingCreateInfo rendering_info{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO,
        .pNext = nullptr,
        .viewMask = {},
        .colorAttachmentCount = 1,
        .pColorAttachmentFormats = &swapchain_.format.format,
        .depthAttachmentFormat = depth_image_.format,
        .stencilAttachmentFormat = {},
    };

    graphics_pipeline_.layout = create_graphics_pipeline_layout();

    const VkGraphicsPipelineCreateInfo pipeline_info{
        .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
        .pNext = &rendering_info, .flags = 0,
        .stageCount = static_cast<uint32_t>(stage_info.size()),
        .pStages = stage_info.data(),
        .pVertexInputState = &vertex_input_info,
        .pInputAssemblyState = &assembly_info,
        .pTessellationState = nullptr,
        .pViewportState = &viewport_info,
        .pRasterizationState = &rasterizer_info,
        .pMultisampleState = &multisample_info,
        .pDepthStencilState = &depth_stencil_info,
        .pColorBlendState = &color_blend_info,
        .pDynamicState = &dyn_state_info,
        .layout = graphics_pipeline_.layout,
        .renderPass = nullptr, .subpass = {},
        .basePipelineHandle = nullptr,
        .basePipelineIndex = -1,
    };

#ifdef _DEBUG
    assert(vkCreateGraphicsPipelines(
        context_.device_,
        nullptr,
        1,
        &pipeline_info,
        nullptr,
        &graphics_pipeline_.pipeline
    ) == VK_SUCCESS);
#else
    vkCreateGraphicsPipelines(
        context_.device_,
        nullptr,
        1,
        &pipeline_info,
        nullptr,
        &graphics_pipeline_.pipeline
    );
#endif
    graphics_pipeline_.shader_module = shader_module;
}

void VulkanRenderer::create_uniform_buffers() noexcept {
#ifdef _DEBUG
    printf("Calling method VulkanRenderer::createUniformBuffers()\n");
#endif
    if (!uniform_buffers_.empty()) {
        for (BufferHandle buf : uniform_buffers_) {
            vkDestroyBuffer(context_.device_, buf.buffer, nullptr);
            vkUnmapMemory(context_.device_, buf.memory);
            vkFreeMemory(context_.device_, buf.memory, nullptr);
        }
        uniform_buffers_.clear();
        uniform_buffer_maps_.clear();
    }

    for (uint32_t i = 0; i < kMaxFramesInFlight; i++) {
        VkDeviceSize buf_size = sizeof(ShaderData);
        BufferHandle buf = create_buffer(buf_size,
            VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT
            | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
            VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT);
        uniform_buffers_.emplace_back(std::move(buf));
        void* data;
#ifdef _DEBUG
        assert(vkMapMemory(
            context_.device_,
            uniform_buffers_[i].memory,
            uniform_buffers_[i].offset,
            buf_size,
            0,
            &data
        ) == VK_SUCCESS);
#else
        vkMapMemory(
            context_.device_,
            uniform_buffers_[i].memory,
            uniform_buffers_[i].offset,
            buf_size,
            0,
            &data
        );
#endif
        uniform_buffer_maps_.emplace_back(std::move(data));
    }
}

void VulkanRenderer::create_command_pool() noexcept {
#ifdef _DEBUG
    printf("Calling method VulkanRenderer::createCommandPool()\n");
#endif
    const VkCommandPoolCreateInfo pool_info{
        .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
        .pNext = nullptr,
        .flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT,
        .queueFamilyIndex = context_.graphics_qf_idx_,
    };
#ifdef _DEBUG
    assert(vkCreateCommandPool(
        context_.device_,
        &pool_info,
        nullptr,
        &command_pool_
    ) == VK_SUCCESS);
#else
    vkCreateCommandPool(context_.device_, &pool_info, nullptr, &command_pool_);
#endif
}

void VulkanRenderer::create_depth_resources() noexcept {
#ifdef _DEBUG
    printf("Calling method VulkanRenderer::createDepthResources()\n");
#endif
    const std::vector<VkFormat> candidates = {
        VK_FORMAT_D32_SFLOAT,
        VK_FORMAT_D32_SFLOAT_S8_UINT,
        VK_FORMAT_D24_UNORM_S8_UINT,
    };

    const uint32_t queue_i = context_.graphics_qf_idx_;

    if (depth_image_.image != nullptr) {
        vkDestroyImageView(context_.device_, depth_image_.view, nullptr);
        vkFreeMemory(context_.device_, depth_image_.memory, nullptr);
        vkDestroyImage(context_.device_, depth_image_.image, nullptr);
    }

    depth_image_.format = context_.find_desired_format(
        candidates,
        VK_IMAGE_TILING_OPTIMAL,
        VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT
    );

    const VkImageCreateInfo img_info{
        .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
        .pNext = nullptr,
        .flags = 0,
        .imageType = VK_IMAGE_TYPE_2D,
        .format = depth_image_.format,
        .extent = {swapchain_.extent.width, swapchain_.extent.height, 1},
        .mipLevels = 1,
        .arrayLayers = 1,
        .samples = VK_SAMPLE_COUNT_1_BIT,
        .tiling = VK_IMAGE_TILING_OPTIMAL,
        .usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT,
        .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
        .queueFamilyIndexCount = 1,
        .pQueueFamilyIndices = &queue_i,
        .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
    };
#ifdef _DEBUG
    assert(vkCreateImage(context_.device_, &img_info, nullptr, &depth_image_.image) == VK_SUCCESS);
#else
    vkCreateImage(context_.device_, &img_info, nullptr, &depth_image_.image);
#endif

    VkMemoryRequirements mem_req;
    vkGetImageMemoryRequirements(context_.device_, depth_image_.image, &mem_req);

    const VkMemoryAllocateInfo alloc_info{
        .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
        .pNext = nullptr,
        .allocationSize = mem_req.size,
        .memoryTypeIndex = context_.find_memory_type(
            mem_req.memoryTypeBits,
            VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT
            | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT
        ),
    };

#ifdef _DEBUG
    assert(vkAllocateMemory(
        context_.device_,
        &alloc_info,
        nullptr,
        &depth_image_.memory
    ) == VK_SUCCESS);
    assert(vkBindImageMemory(
        context_.device_,
        depth_image_.image,
        depth_image_.memory,
        0
    ) == VK_SUCCESS);
#else
    vkAllocateMemory(context_.device_, &alloc_info, nullptr, &depth_image_.memory);
    vkBindImageMemory(context_.device_, depth_image_.image, depth_image_.memory, 0);
#endif
    depth_image_.view = create_image_view(
        depth_image_.image,
        depth_image_.format,
        VK_IMAGE_ASPECT_DEPTH_BIT
    );
}

void VulkanRenderer::create_command_buffers() noexcept {
#ifdef _DEBUG
    printf("Calling method VulkanRenderer::createCommandBuffers()\n");
    assert(command_buffers_.empty());
#endif

    command_buffers_.resize(kMaxFramesInFlight);
    const VkCommandBufferAllocateInfo alloc_info{
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
        .pNext = nullptr,
        .commandPool = command_pool_,
        .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
        .commandBufferCount = static_cast<uint32_t>(command_buffers_.size()),
    };

#ifdef _DEBUG
    assert(vkAllocateCommandBuffers(
        context_.device_,
        &alloc_info,
        command_buffers_.data()
    ) == VK_SUCCESS);
#else
    vkAllocateCommandBuffers(context_.device_, &alloc_info, command_buffers_.data());
#endif
}

void VulkanRenderer::create_sync_objects() noexcept {
#ifdef _DEBUG
    printf("Calling method VulkanRenderer::createSyncObjects()\n");
    assert(sem_present_done_.empty() && sem_render_done_.empty() && draw_fences_.empty());
#endif
    constexpr VkSemaphoreCreateInfo sem_info{
        .sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO,
        .pNext = nullptr,
        .flags = 0,
    };
    constexpr VkFenceCreateInfo fence_info{
        .sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO,
        .pNext = nullptr,
        .flags = VK_FENCE_CREATE_SIGNALED_BIT,
    };

    for (uint32_t i = 0; i < swapchain_.images.size(); i++) {
        VkSemaphore sem;
#ifdef _DEBUG
        assert(vkCreateSemaphore(context_.device_, &sem_info, nullptr, &sem) == VK_SUCCESS);
#else
        vkCreateSemaphore(context_.device_, &sem_info, nullptr, &sem);
#endif
        sem_render_done_.push_back(sem);
    }

    for (uint32_t i = 0; i < kMaxFramesInFlight; i++) {
        VkSemaphore sem;
        VkFence fence;
#ifdef _DEBUG
        assert(vkCreateSemaphore(context_.device_, &sem_info, nullptr, &sem) == VK_SUCCESS);
        sem_present_done_.push_back(sem);
        assert(vkCreateFence(context_.device_, &fence_info, nullptr, &fence) == VK_SUCCESS);
#else
        vkCreateSemaphore(context_.device_, &sem_info, nullptr, &sem);
        sem_present_done_.push_back(sem);
        vkCreateFence(context_.device_, &fence_info, nullptr, &fence);
#endif
        draw_fences_.push_back(fence);
    }

    assert(sem_render_done_.size() == swapchain_.images.size());
    assert(sem_present_done_.size() == kMaxFramesInFlight);
}

BufferHandle VulkanRenderer::create_buffer(
    const VkDeviceSize size,
    const VkMemoryPropertyFlags props,
    const VkBufferUsageFlags usage
) noexcept {
#ifdef _DEBUG
    printf("Calling method VulkanRenderer::createBuffer\n");
#endif
    BufferHandle buf;
    const VkBufferCreateInfo info{
        .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
        .pNext = nullptr,
        .flags = 0,
        .size = size,
        .usage = usage,
        .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
        .queueFamilyIndexCount = 0,
        .pQueueFamilyIndices = nullptr,
    };

#ifdef _DEBUG
    assert(vkCreateBuffer(context_.device_, &info, nullptr, &buf.buffer) == VK_SUCCESS);
#else
    vkCreateBuffer(context_.device_, &info, nullptr, &buf.buffer);
#endif
    VkMemoryRequirements mem_req;
    vkGetBufferMemoryRequirements(context_.device_, buf.buffer, &mem_req);

    const VkMemoryAllocateInfo alloc_info{
        .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
        .pNext = nullptr,
        .allocationSize = mem_req.size,
        .memoryTypeIndex = context_.find_memory_type(mem_req.memoryTypeBits, props),
    };
#ifdef _DEBUG
    assert(vkAllocateMemory(context_.device_, &alloc_info, nullptr, &buf.memory) == VK_SUCCESS);
    assert(vkBindBufferMemory(context_.device_, buf.buffer, buf.memory, buf.offset) == VK_SUCCESS);
#else
    vkAllocateMemory(context_.device_, &alloc_info, nullptr, &buf.memory);
    vkBindBufferMemory(context_.device_, buf.buffer, buf.memory, buf.offset);
#endif
    return buf;
}
}  // namespace graphics::vk_renderer
