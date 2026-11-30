#include <core/types.h>


static void create_swapchain_handle();
static void get_swapchain_images();
static void create_swapchain_views();
static void create_other_attachments();


namespace renderer
{
    void initialize_swapchain()
    {
        create_swapchain_handle();
        get_swapchain_images();
        create_swapchain_views();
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
    vulkan::vkGetSwapchainImagesKHR(renderer::device, renderer::swapchain, &renderer::swapchain_image_count, nullptr);

    if (renderer::swapchain_image_count > renderer::max_swapchain_image_count)
    {
        logger::critical_error(logger::code::vkGetSwapchainImagesKHR, 0);
    }

    vulkan::vkGetSwapchainImagesKHR(renderer::device, renderer::swapchain, &renderer::swapchain_image_count, renderer::swapchain_image_array);
}


static void create_swapchain_views()
{
    VkImageViewCreateInfo image_view_create_info = {};
    image_view_create_info.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    image_view_create_info.viewType = VK_IMAGE_VIEW_TYPE_2D;
    image_view_create_info.format = gpu_info::swapchain->format;
    image_view_create_info.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    image_view_create_info.subresourceRange.levelCount = 1;
    image_view_create_info.subresourceRange.layerCount = 1;

    for (u32 i = 0; i < renderer::swapchain_image_count; ++i)
    {
        image_view_create_info.image = renderer::swapchain_image_array[i];

        const auto result = vulkan::vkCreateImageView(renderer::device, &image_view_create_info, nullptr, &renderer::swapchain_image_view_array[i]);
        if (result)
        {
            logger::critical_error(logger::code::vkCreateImageView_swapchain, result);
        }
    }
}


static void create_other_attachments()
{
    resource::image_t *color, *normal, *mraos, *material, *interaction, *depth;
    resource::image::setup_t image_setup = {};

    image_setup.gpu_local_memory = true;
    image_setup.width = renderer::window_width;
    image_setup.height = renderer::window_height;


    image_setup.id = resource::color_attachment_image_id;
    image_setup.format = gpu_info::format->color_attachment_image;
    image_setup.usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
    image_setup.aspect = VK_IMAGE_ASPECT_COLOR_BIT;

    color = resource::image::create(image_setup);
    if (nullptr == color)
    {
        logger::critical_error(logger::code::create_color_attachment_image, 0);
    }
    renderer::attachment_image.color = color->handle;
    renderer::attachment_image_view.color = color->view;


    image_setup.id = resource::normal_attachment_image_id;
    image_setup.format = gpu_info::format->normal_attachment_image;
    image_setup.usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
    image_setup.aspect = VK_IMAGE_ASPECT_COLOR_BIT;

    normal = resource::image::create(image_setup);
    if (nullptr == normal)
    {
        logger::critical_error(logger::code::create_normal_attachment_image, 0);
    }
    renderer::attachment_image.normal = normal->handle;
    renderer::attachment_image_view.normal = normal->view;


    image_setup.id = resource::mraos_attachment_image_id;
    image_setup.format = gpu_info::format->mraos_attachment_image;
    image_setup.usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
    image_setup.aspect = VK_IMAGE_ASPECT_COLOR_BIT;

    mraos = resource::image::create(image_setup);
    if (nullptr == mraos)
    {
        logger::critical_error(logger::code::create_mraos_attachment_image, 0);
    }
    renderer::attachment_image.mraos = mraos->handle;
    renderer::attachment_image_view.mraos = mraos->view;


    image_setup.id = resource::material_attachment_image_id;
    image_setup.format = gpu_info::format->material_attachment_image;
    image_setup.usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
    image_setup.aspect = VK_IMAGE_ASPECT_COLOR_BIT;

    material = resource::image::create(image_setup);
    if (nullptr == material)
    {
        logger::critical_error(logger::code::create_material_attachment_image, 0);
    }
    renderer::attachment_image.material = material->handle;
    renderer::attachment_image_view.material = material->view;


    image_setup.id = resource::interaction_attachment_image_id;
    image_setup.format = gpu_info::format->interaction_attachment_image;
    image_setup.usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
    image_setup.aspect = VK_IMAGE_ASPECT_COLOR_BIT;

    interaction = resource::image::create(image_setup);
    if (nullptr == interaction)
    {
        logger::critical_error(logger::code::create_interaction_attachment_image, 0);
    }
    renderer::attachment_image.interaction = interaction->handle;
    renderer::attachment_image_view.interaction = interaction->view;


    image_setup.id = resource::depth_attachment_image_id;
    image_setup.format = gpu_info::format->depth_attachment_image;
    image_setup.usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
    image_setup.aspect = VK_IMAGE_ASPECT_DEPTH_BIT;

    depth = resource::image::create(image_setup);
    if (nullptr == depth)
    {
        logger::critical_error(logger::code::create_depth_attachment_image, 0);
    }
    renderer::attachment_image.depth = depth->handle;
    renderer::attachment_image_view.depth = depth->view;


    assert(resource::shader::color_attachment_image_idx == color->descriptor_index);
    assert(resource::shader::normal_attachment_image_idx == normal->descriptor_index);
    assert(resource::shader::depth_attachment_image_idx == depth->descriptor_index);
    assert(resource::shader::interaction_attachment_image_idx == interaction->descriptor_index);
    assert(resource::shader::mraos_attachment_image_idx == mraos->descriptor_index);
    assert(resource::shader::material_attachment_image_idx == material->descriptor_index);
}
