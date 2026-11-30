#include <core/types.h>


namespace settings
{
    void initialize()
    {
        memory::temporary_block_1_size = 2 << 20;
        memory::temporary_block_2_size = 2 << 20;
        memory::core_block_size = 2 << 20;

        memory::buffer_resource_pool_size = 128;
        memory::image_resource_pool_size = 128;
        memory::image_sampler_resource_pool_size = 128;
        memory::shader_resource_pool_size = 128;
        memory::pipeline_resource_pool_size = 128;
        memory::material_resource_pool_size = 128;
        memory::mesh_resource_pool_size = 128;

        memory::gpu_transfer_work_buffer_size = 4 << 20;

        memory::gpu_block_array_size = 128;
        memory::free_allocation_array_size = 128;

        memory::frame_mesh_indirect_draw_cmd_data_buffer_size = 2 << 20;
        memory::frame_mesh_indirect_draw_cmd_buffer_size = 2 << 20;
        memory::frame_mesh_instance_index_buffer_size = 2 << 20;
        memory::frame_mesh_instance_buffer_size = 2 << 20;
        memory::frame_material_buffer_size = 2 << 20;
        memory::frame_ui_instance_buffer_size = 2 << 20;

        //TODO:  move to some global frame config
        constexpr u32 max_render_width = 1920;
        constexpr u32 max_render_height = 1080;
        constexpr u32 min_tile_shift = 5; //4=16x16, 5=32x32, 6=64x64
        constexpr u32 min_tile_size = 1u << min_tile_shift;
        const u32 max_grid_width = math::divide_round_up(max_render_width, min_tile_size);
        const u32 max_grid_height = math::divide_round_up(max_render_height, min_tile_size);
        const u32 max_tile_count = max_grid_width * max_grid_height;
        constexpr u32 max_slice_count = 32;
        constexpr u32 max_light_count = 1024;
        constexpr u32 light_index_budget_per_cluster = 8;
        constexpr u32 max_word_count = (max_light_count + 31u) / 32u;
        const u32 max_cluster_count = max_tile_count * max_slice_count;
        const u32 max_light_index_capacity = max_cluster_count * light_index_budget_per_cluster;
        memory::frame_light_buffer_size = max_light_count * sizeof(resource::shader::light_t);
        memory::frame_light_preparation_data_buffer_size = max_light_count * sizeof(resource::shader::light_preparation_data_t);
        memory::frame_light_slice_mask_buffer_size = max_slice_count * max_word_count * sizeof(u32);
        memory::frame_light_tile_mask_buffer_size = max_tile_count * max_word_count * sizeof(u32);
        memory::frame_light_cluster_buffer_size = max_cluster_count * sizeof(resource::shader::light_cluster_t);
        memory::frame_light_index_buffer_size = max_light_index_capacity * sizeof(u32);


        application::version.major = 1;
        application::version.minor = 1;
        application::version.patch = 1;
        application::version.revision = 1;
        strcpy(application::name, "deltaGame");
        wcscpy(application::name_c16, L"deltaGame");

        renderer::device_id = 0xffffffff;
        renderer::device_vendor_id = 0xffffffff;
        renderer::vsync = true;

        window::x_position = window::default_x_position;
        window::y_position = window::default_y_position;
        window::width = 1280;
        window::height = 720;
        window::fullscreen_mode = false;
    }
}