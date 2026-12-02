#pragma once


// ==================================================
// log codes
// ==================================================
namespace logger
{
    enum class code : u32
    {
        initialize_memory_block,
        initialize_resource_pool,
        initialize_array,
        initialize_gpu_block,
        allocate_from_image_resource_pool,
        allocate_from_mesh_resource_pool,
        allocate_from_shader_resource_pool,
        allocate_from_buffer_resource_pool,
        allocate_from_material_resource_pool,
        allocate_from_pipeline_resource_pool,
        allocate_from_image_sampler_resource_pool,
        allocate_from_free_allocation_array,
        allocate_from_gpu_block_array,
        invalid_gpu_memory_type,

        open_resource_package,

        vkCreateImage,
        vkCreateImageView,
        vkCreateShaderModule,
        vkCreateSampler,
        vkCreateBuffer,
        vkAllocateMemory,
        bad_attachment_descriptor_idx,
        create_mraos_attachment_image,
        create_depth_attachment_image,
        create_normal_attachment_image,
        create_color_attachment_image,
        create_material_attachment_image,
        create_interaction_attachment_image,
        vkCreateGraphicsPipelines,
        vkCreateComputePipelines,
        bad_pipeline_layout,
        missing_vertex_shader,
        missing_fragment_shader,
        missing_compute_shader,
        vkCreateDescriptorSetLayout_frame_data,
        vkCreateDescriptorSetLayout_image_data,
        vkCreateDescriptorSetLayout_ui_data,
        vkCreateDescriptorSetLayout_mesh_data,
        vkCreateDescriptorSetLayout_light_preparation_data,
        vkCreateDescriptorSetLayout_light_culling_data,
        vkCreateDescriptorSetLayout_mesh_cull_data,
        vkCreatePipelineLayout_draw_mesh,
        vkCreatePipelineLayout_draw_ui,
        vkCreatePipelineLayout_post_process,
        vkCreatePipelineLayout_mesh_culling,
        vkCreatePipelineLayout_light_preparation,
        vkCreatePipelineLayout_light_culling,
        missing_index_buffer,
        missing_position_vertex_buffer,
        missing_attribute_vertex_buffer,
        mesh_buffer_stride_mismatch,
        mesh_gpu_upload_failed,
        reserve_index_buffer_space,
        reserve_position_vertex_buffer_space,
        reserve_attribute_vertex_buffer_space,
        missing_pipeline,
        missing_sampler,

        load_vulkan_dll,

        query_performance_frequency,
        query_performance_counter,

        register_mouse,

        RegisterClassExA,
        CreateWindowExA,
        vkCreateWin32SurfaceKHR,

        vkCreateInstance,
        vkCreateDebugUtilsMessengerEXT,
        vkEnumeratePhysicalDevices,
        missing_vk_device,
        vkCreateDevice,
        create_device_queue_mutex,

        vkCreateSwapchainKHR,
        vkGetSwapchainImagesKHR,
        vkCreateImageView_swapchain,
        vkCreateSemaphore_swapchain,

        vkCreateFence_gpu_transfer_work,
        vkCreateSemaphore_gpu_transfer_work,
        vkCreateCommandPool_gpu_transfer_work,
        vkAllocateCommandBuffers_gpu_transfer_work,
        create_gpu_transfer_work_staging_buffer,
        vkMapMemory_gpu_transfer_work_staging_buffer,
        vkGetFenceStatus_gpu_transfer_work,
        vkBeginCommandBuffer_gpu_transfer_work,
        vkEndCommandBuffer_gpu_transfer_work,
        vkQueueSubmit2_gpu_transfer_work,

        vkCreateSemaphore_frame,
        vkCreateFence_frame,
        vkCreateCommandPool_frame,
        vkAllocateCommandBuffers_frame,
        vkCreateDescriptorPool_frame,
        vkAllocateDescriptorSets_frame,
        create_frame_data_buffer,

        vkWaitForFences_frame,
        vkResetFences_frame,
        vkAcquireNextImageKHR,
        frame_data_transfer,
        vkBeginCommandBuffer_compute,
        vkEndCommandBuffer_compute,
        vkQueueSubmit2_compute,
        vkBeginCommandBuffer_graphics,
        vkEndCommandBuffer_graphics,
        vkQueueSubmit2_graphics,
        vkQueuePresentKHR,
    };
}


// ==================================================
// log variables
// ==================================================
namespace logger
{

}


// ==================================================
// log functions
// ==================================================
namespace logger
{
    void error(code code, const c8* identifier);
    void error(code code, s32 identifier);
    void error(code code, u32 identifier);
    void critical_error(code code, u32 identifier);
    void critical_error(code code, s32 identifier);
}
