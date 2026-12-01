#pragma once


// ==================================================
// renderer constants
// ==================================================
namespace renderer
{
    constexpr u32 frames_in_flight = 2;

    constexpr u32 max_render_width = 1920;
    constexpr u32 max_render_height = 1080;
    constexpr u32 max_swapchain_image_count = 4;
}


// ==================================================
// renderer variables
// ==================================================
namespace renderer
{
    inline HWND window_handle = nullptr;
    inline HINSTANCE window_instance = nullptr;
    inline VkInstance vulkan_instance = nullptr;
    inline VkSurfaceKHR window_surface = nullptr;

    inline u32 current_frame = 0;

    inline u16 window_width = 0;
    inline u16 window_height = 0;
    inline VkSwapchainKHR swapchain = nullptr;
    inline u32 swapchain_image_count = 0;
    inline VkImage swapchain_image_array[max_swapchain_image_count] = {};
    inline VkImageView swapchain_image_view_array[max_swapchain_image_count] = {};

    struct image_t
    {
        VkImage color;
        VkImage mraos;
        VkImage material;
        VkImage interaction[frames_in_flight];
        VkImage normal;
        VkImage depth;
    };
    struct image_view_t
    {
        VkImageView color;
        VkImageView mraos;
        VkImageView material;
        VkImageView interaction[frames_in_flight];
        VkImageView normal;
        VkImageView depth;
    };
    inline image_t attachment_image = {};
    inline image_view_t attachment_image_view = {};

    struct frame_t
    {
        VkDescriptorPool descriptor_pool;
        struct
        {
            VkDescriptorSet frame_data;
            VkDescriptorSet mesh_data;
            VkDescriptorSet image_data;
            VkDescriptorSet ui_data;
            VkDescriptorSet mesh_cull_data;
            VkDescriptorSet light_preparation_data;
            VkDescriptorSet light_data;
            VkDescriptorSet draw_mesh_array[resource::pipeline_layout::draw_mesh::descriptor_count];
            VkDescriptorSet mesh_culling_array[resource::pipeline_layout::mesh_culling::descriptor_count];
            VkDescriptorSet light_accumulator_array[resource::pipeline_layout::light_accumulator::descriptor_count];
            VkDescriptorSet draw_ui_array[resource::pipeline_layout::draw_ui::descriptor_count];
            VkDescriptorSet light_preparation_array[resource::pipeline_layout::light_preparation::descriptor_count];
            VkDescriptorSet light_culling_array[resource::pipeline_layout::light_culling::descriptor_count];
        } descriptor_set;

        resource::gpu_transfer_work_t* gpu_transfer_work;

        VkBuffer data_buffer;
        struct
        {
            u32 frame_uniform;
            u32 mesh_indirect_draw_cmds_data;
            u32 mesh_indirect_draw_cmds;
            u32 mesh_instance_indices;
            u32 mesh_instances;
            u32 materials;
            u32 lights;
            u32 light_preparation_data;
            u32 light_index_counter;
            u32 light_clusters;
            u32 light_tile_masks;
            u32 light_slice_masks;
            u32 light_indices;
            u32 ui_instances;
        } data_offset;

        VkFence work_completed;
        u32 acquired_swapchain_image_idx;
        VkSemaphore acquired_swapchain_image;
        VkSemaphore geometry_pass_completed;
        VkSemaphore post_process_pass_completed;
        VkSemaphore gpu_transfer_completed;
        VkSemaphore mesh_culling_completed;
        VkSemaphore light_culling_completed;

        struct
        {
            u32 compute_wave_size;
            u32 max_workgroup_size_x;
            u32 max_workgroup_size_y;

            struct
            {
                VkPipeline handle;
                VkPipelineLayout layout;
            } light_accumulator;

            struct
            {
                VkPipeline handle;
                VkPipelineLayout layout;
            } mesh_culling;

            struct
            {
                VkPipeline handle;
                VkPipelineLayout layout;
            } light_preparation;

            struct
            {
                VkPipeline handle;
                VkPipelineLayout layout;
            } light_tile_culling;

            struct
            {
                VkPipeline handle;
                VkPipelineLayout layout;
            } light_slice_culling;

            struct
            {
                VkPipeline handle;
                VkPipelineLayout layout;
            } light_cluster_compaction;
        } pipeline;


        VkCommandPool default_command_pool;
        VkCommandBuffer draw_geometry_cmd_buffer;
        VkCommandBuffer post_process_cmd_buffer;
        VkCommandBuffer mesh_culling_cmd_buffer;
        VkCommandBuffer light_preparation_cmd_buffer;
    };
    inline frame_t frames[frames_in_flight] = {};

    inline VkDevice device = nullptr;
    inline HANDLE queue_mutex = nullptr;
    inline VkQueue default_queue = nullptr;
}


// ==================================================
// renderer functions
// ==================================================
namespace renderer
{
    void initialize();
    void initialize_vulkan();
    void initialize_device();
    void initialize_swapchain();
    void initialize_frames_descriptors();
    void initialize_frames();

    void lock_queue_mutex();
    void unlock_queue_mutex();

    void draw_frame();
}