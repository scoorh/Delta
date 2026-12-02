#include <core/types.h>


static void create_swapchain_handle();
static void get_swapchain_images();
static void create_swapchain_image_resources();
static void create_other_attachments();


namespace renderer
{
    void initialize_swapchain()
    {
        create_swapchain_handle();
        get_swapchain_images();
        create_swapchain_image_resources();
        create_other_attachments();
    }
}


static void create_swapchain_handle()
{
    VkSwapchainCreateInfoKHR swapchain_create_info = {};
    swapchain_create_info.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
    swapchain_create_info.surface = renderer::window_surface;
    swapchain_create_info.minImageCount = gpu_info::swapchain->min_image_count;
    swapchain_create_info.imageFormat = gpu_info::swapchain->format;
    swapchain_create_info.imageColorSpace = gpu_info::swapchain->color_space;
    swapchain_create_info.imageExtent.width = renderer::window_width;
    swapchain_create_info.imageExtent.height = renderer::window_height;
    swapchain_create_info.imageArrayLayers = 1;
    swapchain_create_info.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    swapchain_create_info.preTransform = VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR;
    swapchain_create_info.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    swapchain_create_info.presentMode = VK_PRESENT_MODE_FIFO_KHR;

    if (settings::renderer::vsync)
    {
        if (gpu_info::swapchain->mailbox_present_mode)
        {
            swapchain_create_info.presentMode = VK_PRESENT_MODE_MAILBOX_KHR;
        }
    }
    else
    {
        if (gpu_info::swapchain->immediate_present_mode)
        {
            swapchain_create_info.presentMode = VK_PRESENT_MODE_IMMEDIATE_KHR;
        }
    }

    const VkResult result = vulkan::vkCreateSwapchainKHR(renderer::device, &swapchain_create_info, nullptr, &renderer::swapchain);
    if (result)
    {
        logger::critical_error(logger::code::vkCreateSwapchainKHR, result);
    }
}


static void get_swapchain_images()
{
    VkResult result = vulkan::vkGetSwapchainImagesKHR(renderer::device, renderer::swapchain, &renderer::swapchain_image_count, nullptr);
    if (result != VK_SUCCESS)
        logger::critical_error(logger::code::vkGetSwapchainImagesKHR, result);

    if (renderer::swapchain_image_count == 0 || renderer::swapchain_image_count > renderer::max_swapchain_image_count)
    {
        logger::critical_error(logger::code::vkGetSwapchainImagesKHR, 0);
    }

    result = vulkan::vkGetSwapchainImagesKHR(renderer::device, renderer::swapchain, &renderer::swapchain_image_count, renderer::swapchain_image_array);
    if (result != VK_SUCCESS)
        logger::critical_error(logger::code::vkGetSwapchainImagesKHR, result);
}


static void create_swapchain_image_resources()
{
    VkImageViewCreateInfo image_view_create_info = {};
    image_view_create_info.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    image_view_create_info.viewType = VK_IMAGE_VIEW_TYPE_2D;
    image_view_create_info.format = gpu_info::swapchain->format;
    image_view_create_info.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    image_view_create_info.subresourceRange.levelCount = 1;
    image_view_create_info.subresourceRange.layerCount = 1;

    VkSemaphoreCreateInfo semaphore_create_info = {};
    semaphore_create_info.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

    for (u32 i = 0; i < renderer::swapchain_image_count; ++i)
    {
        image_view_create_info.image = renderer::swapchain_image_array[i];

        const auto result = vulkan::vkCreateImageView(renderer::device, &image_view_create_info, nullptr, &renderer::swapchain_image_view_array[i]);
        if (result)
        {
            logger::critical_error(logger::code::vkCreateImageView_swapchain, result);
        }

        const auto semaphore_result = vulkan::vkCreateSemaphore(renderer::device, &semaphore_create_info, nullptr, &renderer::swapchain_present_wait_semaphores[i]);
        if (semaphore_result)
        {
            logger::critical_error(logger::code::vkCreateSemaphore_swapchain, semaphore_result);
        }
    }
}


static void create_other_attachments()
{
    resource::image::setup_t image_setup = {};
    image_setup.gpu_local_memory = true;
    image_setup.width = renderer::max_render_width;
    image_setup.height = renderer::max_render_height;

    struct _init_t
    {
        resource::image_t* dst;
        VkImage* idst;
        VkImageView* vdst;
        u16 id;
        u16 descriptor_idx;
        VkFormat format;
        VkImageUsageFlags usage;
        VkImageAspectFlags aspect;
        logger::code error;
    };
    constexpr u32 init_count = 7;
    _init_t t[init_count];

    t[0] = {
        .dst = nullptr, .idst = &renderer::attachment_image.color, .vdst = &renderer::attachment_image_view.color,
        .id = resource::color_attachment_image_id,
        .descriptor_idx = resource::shader::color_attachment_image_idx,
        .format = gpu_info::format->color_attachment_image, .usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, .aspect = VK_IMAGE_ASPECT_COLOR_BIT,
        .error = logger::code::create_color_attachment_image,
    };
    t[1] = {
        .dst = nullptr, .idst = &renderer::attachment_image.normal, .vdst = &renderer::attachment_image_view.normal,
        .id = resource::normal_attachment_image_id,
        .descriptor_idx = resource::shader::normal_attachment_image_idx,
        .format = gpu_info::format->normal_attachment_image, .usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, .aspect = VK_IMAGE_ASPECT_COLOR_BIT,
        .error = logger::code::create_normal_attachment_image,
    };
    t[2] = {
        .dst = nullptr, .idst = &renderer::attachment_image.mraos, .vdst = &renderer::attachment_image_view.mraos,
        .id = resource::mraos_attachment_image_id,
        .descriptor_idx = resource::shader::mraos_attachment_image_idx,
        .format = gpu_info::format->mraos_attachment_image, .usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, .aspect = VK_IMAGE_ASPECT_COLOR_BIT,
        .error = logger::code::create_mraos_attachment_image,
    };
    t[3] = {
        .dst = nullptr, .idst = &renderer::attachment_image.material, .vdst = &renderer::attachment_image_view.material,
        .id = resource::material_attachment_image_id,
        .descriptor_idx = resource::shader::material_attachment_image_idx,
        .format = gpu_info::format->material_attachment_image, .usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, .aspect = VK_IMAGE_ASPECT_COLOR_BIT,
        .error = logger::code::create_material_attachment_image,
    };
    t[4] = {
        .dst = nullptr, .idst = &renderer::attachment_image.depth, .vdst = &renderer::attachment_image_view.depth,
        .id = resource::depth_attachment_image_id,
        .descriptor_idx = resource::shader::depth_attachment_image_idx,
        .format = gpu_info::format->depth_attachment_image, .usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, .aspect = VK_IMAGE_ASPECT_DEPTH_BIT,
        .error = logger::code::create_depth_attachment_image,
    };

    for (u32 ti = 5, f = 0; f < renderer::frames_in_flight; ++f)
    {
        t[ti + f] = {
            .dst = nullptr, .idst = &renderer::attachment_image.interaction[f], .vdst = &renderer::attachment_image_view.interaction[f],
            .id = (u16)(resource::interaction_attachment_image_id + f),
            .descriptor_idx = 0xffff,
            .format = gpu_info::format->interaction_attachment_image, .usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, .aspect = VK_IMAGE_ASPECT_COLOR_BIT,
            .error = logger::code::create_interaction_attachment_image,
        };
    }


    for (u32 i = 0; i < init_count; ++i)
    {
        image_setup.id = t[i].id;
        image_setup.format = t[i].format;
        image_setup.usage = t[i].usage;
        image_setup.aspect = t[i].aspect;
        t[i].dst = resource::image::create(image_setup);

        if (t[i].dst == nullptr)
            logger::critical_error(t[i].error, 0);
        if (t[i].descriptor_idx != 0xffff &&
            t[i].dst->descriptor_index != t[i].descriptor_idx)
            logger::critical_error(logger::code::bad_attachment_descriptor_idx, i);

        *t[i].idst = t[i].dst->handle;
        *t[i].vdst = t[i].dst->view;
    }
}
