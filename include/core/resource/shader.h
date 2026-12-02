#pragma once


// ==================================================
// resource types
// ==================================================
namespace resource
{
    // ==================================================
    // shader types
    // ==================================================
    namespace shader
    {
        // ==================================================
        // constants declarations are exported to glsl with same name
        // ==================================================
        inline namespace constants
        {
            constexpr u32 compute_wave_size = 32;
            constexpr u32 light_culling_workgroup_size = 128;
            constexpr u32 light_culling_tile_shift = 5; // 4=16x16, 5=32x32, 6=64x64
            constexpr u32 light_culling_tile_size = 1u << light_culling_tile_shift;
            constexpr u32 light_culling_slice_count = 32;
            constexpr u32 invalid_light_offset = 0xffffffffu;
            constexpr s32 light_accumulator_debug = 0;

            constexpr u32 color_attachment_image_idx = 0;
            constexpr u32 normal_attachment_image_idx = 1;
            constexpr u32 mraos_attachment_image_idx = 2;
            constexpr u32 material_attachment_image_idx = 3;
            constexpr u32 depth_attachment_image_idx = 4;

            constexpr f32 min_roughness = 0.045f;
            constexpr u32 invalid_material_idx = 0xffffu;
            constexpr u32 directional_light_type = 1;
            constexpr u32 point_light_type = 2;
            constexpr u32 spot_light_type = 3;
        }

        //TODO:  duplicate of renderer::
        constexpr u32 max_render_width = 1920;
        constexpr u32 max_render_height = 1080;
        constexpr u32 max_light_count = 1024;
        constexpr u32 light_culling_max_grid_width = math::divide_round_up(max_render_width, light_culling_tile_size);
        constexpr u32 light_culling_max_grid_height = math::divide_round_up(max_render_height, light_culling_tile_size);
        constexpr u32 light_culling_max_tile_count = light_culling_max_grid_width * light_culling_max_grid_height;
        constexpr u32 light_culling_max_cluster_count = light_culling_max_tile_count * light_culling_slice_count;
        constexpr u32 light_culling_index_budget_per_cluster = 8;
        constexpr u32 light_culling_max_light_index_capacity = light_culling_max_cluster_count * light_culling_index_budget_per_cluster;


        // ==================================================
        // frame uniform
        // ==================================================
        struct frame_uniform_t
        {
            math::matrix4x4_t view;
            math::matrix4x4_t projection;
            math::matrix4x4_t view_projection;
            math::matrix4x4_t inverse_projection;

            union
            {
                math::vector4_t packed0;

                struct
                {
                    struct
                    {
                        f32 width;
                        f32 height;
                    } viewport_size;

                    struct
                    {
                        f32 width;
                        f32 height;
                    } ndc_scale;
                };
            };

            math::vector4_t camera_position;

            union
            {
                math::vector4_t packed1;

                struct
                {
                    f32 camera_near_z;
                    f32 camera_far_z;
                };
            };
        };

        static_assert(sizeof(frame_uniform_t) % 16 == 0);


        // ==================================================
        // material
        // ==================================================
        struct material_t
        {
            math::linear_color_t color;
            math::linear_color_t shadow_tint;
            f32 shadow_threshold;
            f32 shadow_softness;
            math::linear_color_t outline_color;
            math::vector2_t depth_threshold_sq;
            union
            {
                u32 packed1;
                struct
                {
                    u16 outline_priority;
                    u16 outline_group;
                };
            };
            u32 _pad1;
        };

        static_assert(sizeof(material_t) % 16 == 0);


        // ==================================================
        // light preparation data
        // ==================================================
        struct light_preparation_data_t
        {
            math::vector3_t position_ws;
            f32 _pad0;
            math::vector3_t direction_ws;
            f32 _pad1;
        };

        static_assert(sizeof(light_preparation_data_t) % 16 == 0);


        // ==================================================
        // light
        // ==================================================
        enum class light_type_e : u32
        {
            directional = directional_light_type,
            point = point_light_type,
            spot = spot_light_type
        };

        struct light_t
        {
            math::vector3_t position_vs;
            f32 radius_sq;
            math::vector3_t direction_vs;
            f32 inverse_radius_sq;
            union
            {
                math::vector4_t packed0;
                struct
                {
                    math::vector3_t color;
                    f32 intensity;
                };
            };
            f32 angle_scale;
            f32 angle_offset;
            light_type_e type;
            u32 shadow_idx;
        };

        static_assert(sizeof(light_t) % 16 == 0);
        static_assert(sizeof(light_t::type) == 4);


        // ==================================================
        // light cluster
        // ==================================================
        struct light_cluster_t
        {
            u32 offset;
            u32 count;
        };



        // ==================================================
        // mesh instance
        // ==================================================
        struct mesh_instance_t
        {
            union
            {
                math::vector4_t packed0;

                struct
                {
                    f32 world_matrix_c0_x;
                    f32 world_matrix_c1_x;
                    f32 world_matrix_c2_x;
                    f32 world_matrix_c3_x;
                };
            };

            union
            {
                math::vector4_t packed1;

                struct
                {
                    f32 world_matrix_c0_y;
                    f32 world_matrix_c1_y;
                    f32 world_matrix_c2_y;
                    f32 world_matrix_c3_y;
                };
            };

            union
            {
                math::vector4_t packed2;

                struct
                {
                    f32 world_matrix_c0_z;
                    f32 world_matrix_c1_z;
                    f32 world_matrix_c2_z;
                    f32 world_matrix_c3_z;
                };
            };

            union
            {
                u32 packed3;

                struct
                {
                    u16 position_vertex_ssbo_idx;
                    u16 attribute_vertex_ssbo_idx;
                };
            };

            union
            {
                u32 packed4;

                struct
                {
                    u16 material_idx;
                    u16 interaction_id;
                };
            };
            union
            {
                u32 packed5;

                struct
                {
                    u8 outline_pixel_size;
                    u8 _pad01;
                    u8 _pad02;
                    u8 _pad03;
                };
            };

            u32 _pad3;
        };

        static_assert(sizeof(mesh_instance_t) % 16 == 0);


        // ==================================================
        // ui instance
        // ==================================================
        struct ui_instance_t
        {
            union
            {
                math::vector4_t packed0;

                struct
                {
                    f32 position_x;
                    f32 position_y;
                    f32 width;
                    f32 height;
                };
            };

            union
            {
                u32 packed1;

                struct
                {
                    u16 interaction_id;
                    u16 _pad0;
                };
            };

            u32 _pad1;
            u32 _pad3;
            u32 _pad2;
        };

        static_assert(sizeof(ui_instance_t) % 16 == 0);


        // ==================================================
        // mesh indirect draw cmd
        // ==================================================
        struct mesh_indirect_draw_cmd_t
        {
            u32 index_count;
            u32 instance_count;
            u32 first_index;
            u32 vertex_offset;
            u32 first_instance;
        };

        static_assert(sizeof(mesh_indirect_draw_cmd_t) % 4 == 0);


        // ==================================================
        // mesh indirect draw cmd data
        // ==================================================
        struct mesh_indirect_draw_cmd_data_t
        {
            u32 initial_instance_count;
        };

        static_assert(sizeof(mesh_indirect_draw_cmd_data_t) % 4 == 0);


        // ==================================================
        // mesh instance index
        // ==================================================
        struct mesh_instance_index_t
        {
            u32 index;
        };

        static_assert(sizeof(mesh_instance_index_t) % 4 == 0);
    }


    // ==================================================
    // descriptor set layout, binding idx is exported to glsl
    // ==================================================
    namespace descriptor_set_layout
    {
        constexpr u32 count = 7;


        // ==================================================
        // frame data
        // ==================================================
        namespace frame_data
        {
            constexpr u32 idx = 0;

            constexpr u32 uniform_binding_idx = 0;
            constexpr u32 materials_ssbo_binding_idx = 1;

            constexpr u32 uniform_buffer_count = 1;
            constexpr u32 sampler_count = 0;
            constexpr u32 sampled_image_count = 0;
            constexpr u32 storage_buffer_count = 1;
        }


        // ==================================================
        // mesh cull data
        // ==================================================
        namespace mesh_cull_data
        {
            constexpr u32 idx = 1;

            constexpr u32 instance_indices_ssbo_binding_idx = 0;
            constexpr u32 indirect_draw_cmd_data_ssbo_binding_idx = 1;
            constexpr u32 indirect_draw_cmd_ssbo_binding_idx = 2;
            constexpr u32 instances_ssbo_binding_idx = 3;

            constexpr u32 uniform_buffer_count = 0;
            constexpr u32 sampler_count = 0;
            constexpr u32 sampled_image_count = 0;
            constexpr u32 storage_buffer_count = 4;
        }


        // ==================================================
        // mesh data
        // ==================================================
        namespace mesh_data
        {
            constexpr u32 idx = 2;

            constexpr u32 vertex_ssbo_array_binding_idx = 0;
            constexpr u32 instance_indices_ssbo_binding_idx = 1;
            constexpr u32 instances_ssbo_binding_idx = 2;

            constexpr u32 vertex_ssbo_array_binding_size = 1024;

            constexpr u32 uniform_buffer_count = 0;
            constexpr u32 sampler_count = 0;
            constexpr u32 sampled_image_count = 0;
            constexpr u32 storage_buffer_count = 2 + vertex_ssbo_array_binding_size;
        }


        // ==================================================
        // image data
        // ==================================================
        namespace image_data
        {
            constexpr u32 idx = 3;

            constexpr u32 sampled_images_binding_idx = 0;
            constexpr u32 samplers_binding_idx = 1;

            constexpr u32 sampled_images_binding_size = 1024;
            constexpr u32 samplers_binding_size = 128;

            constexpr u32 uniform_buffer_count = 0;
            constexpr u32 sampler_count = samplers_binding_size;
            constexpr u32 sampled_image_count = sampled_images_binding_size;
            constexpr u32 storage_buffer_count = 0;
        }


        // ==================================================
        // ui data
        // ==================================================
        namespace ui_data
        {
            constexpr u32 idx = 4;

            constexpr u32 instances_ssbo_binding_idx = 0;

            constexpr u32 uniform_buffer_count = 0;
            constexpr u32 sampler_count = 0;
            constexpr u32 sampled_image_count = 0;
            constexpr u32 storage_buffer_count = 1;
        }


        // ==================================================
        // light preparation
        // ==================================================
        namespace light_preparation
        {
            constexpr u32 idx = 5;

            constexpr u32 light_data_ssbo_binding_idx = 0;
            constexpr u32 tile_mask_ssbo_binding_idx = 1;
            constexpr u32 slice_mask_ssbo_binding_idx = 2;
            constexpr u32 index_counter_ssbo_binding_idx = 3;

            constexpr u32 uniform_buffer_count = 0;
            constexpr u32 sampler_count = 0;
            constexpr u32 sampled_image_count = 0;
            constexpr u32 storage_buffer_count = 4;
        }


        // ==================================================
        // light culling
        // ==================================================
        namespace light_data
        {
            constexpr u32 idx = 6;

            constexpr u32 clusters_ssbo_binding_idx = 0;
            constexpr u32 index_ssbo_binding_idx = 1;
            constexpr u32 lights_ssbo_binding_idx = 2;

            constexpr u32 uniform_buffer_count = 0;
            constexpr u32 sampler_count = 0;
            constexpr u32 sampled_image_count = 0;
            constexpr u32 storage_buffer_count = 3;
        }
    }


    union descriptor_set_layout_t
    {
        struct
        {
            VkDescriptorSetLayout frame_data;
            VkDescriptorSetLayout mesh_cull_data;
            VkDescriptorSetLayout mesh_data;
            VkDescriptorSetLayout image_data;
            VkDescriptorSetLayout ui_data;
            VkDescriptorSetLayout light_preparation_data;
            VkDescriptorSetLayout light_data;
        };

        VkDescriptorSetLayout array[descriptor_set_layout::count];
    };
    static_assert(offsetof(descriptor_set_layout_t, array[descriptor_set_layout::frame_data::idx]) == offsetof(descriptor_set_layout_t, frame_data));
    static_assert(offsetof(descriptor_set_layout_t, array[descriptor_set_layout::mesh_data::idx]) == offsetof(descriptor_set_layout_t, mesh_data));
    static_assert(offsetof(descriptor_set_layout_t, array[descriptor_set_layout::mesh_cull_data::idx]) == offsetof(descriptor_set_layout_t, mesh_cull_data));
    static_assert(offsetof(descriptor_set_layout_t, array[descriptor_set_layout::ui_data::idx]) == offsetof(descriptor_set_layout_t, ui_data));
    static_assert(offsetof(descriptor_set_layout_t, array[descriptor_set_layout::image_data::idx]) == offsetof(descriptor_set_layout_t, image_data));
    static_assert(offsetof(descriptor_set_layout_t, array[descriptor_set_layout::light_preparation::idx]) == offsetof(descriptor_set_layout_t, light_preparation_data));
    static_assert(offsetof(descriptor_set_layout_t, array[descriptor_set_layout::light_data::idx]) == offsetof(descriptor_set_layout_t, light_data));


    // ==================================================
    // pipeline layout, set idx is exported to glsl
    // ==================================================
    namespace pipeline_layout
    {
        constexpr u32 count = 6;


        // ==================================================
        // cull mesh
        // ==================================================
        namespace mesh_culling
        {
            constexpr u32 idx = 1;

            constexpr u32 descriptor_count = 2;

            constexpr u32 frame_data_descriptor_idx = 0;
            constexpr u32 mesh_cull_data_descriptor_idx = 1;

            struct push_constant_t
            {
                u32 instance_count;
                u32 indirect_draw_cmd_count;
            };
        }


        // ==================================================
        // draw mesh
        // ==================================================
        namespace draw_mesh
        {
            constexpr u32 idx = 2;

            constexpr u32 descriptor_count = 3;

            constexpr u32 frame_data_descriptor_idx = 0;
            constexpr u32 mesh_data_descriptor_idx = 1;
            constexpr u32 image_data_descriptor_idx = 2;

            constexpr u32 color_attachment_count = 5;
            constexpr u32 color_attachment_idx = 0;
            constexpr u32 mraos_attachment_idx = 1;
            constexpr u32 material_attachment_idx = 2;
            constexpr u32 normal_attachment_idx = 3;
            constexpr u32 interaction_attachment_idx = 4;
        }


        // ==================================================
        // draw ui
        // ==================================================
        namespace draw_ui
        {
            constexpr u32 idx = 0;

            constexpr u32 descriptor_count = 3;

            constexpr u32 frame_data_descriptor_idx = 0;
            constexpr u32 ui_data_descriptor_idx = 1;
            constexpr u32 image_data_descriptor_idx = 2;

            constexpr u32 color_attachment_count = 5;
            constexpr u32 color_attachment_idx = 0;
            constexpr u32 mraos_attachment_idx = 1;
            constexpr u32 material_attachment_idx = 2;
            constexpr u32 normal_attachment_idx = 3;
            constexpr u32 interaction_attachment_idx = 4;
        }


        // ==================================================
        // light accumulator
        // ==================================================
        namespace light_accumulator
        {
            constexpr u32 idx = 3;

            constexpr u32 descriptor_count = 3;

            constexpr u32 frame_data_descriptor_idx = 0;
            constexpr u32 image_data_descriptor_idx = 1;
            constexpr u32 light_data_descriptor_idx = 2;

            constexpr u32 color_attachment_count = 1;
            constexpr u32 color_attachment_idx = 0;

            struct push_constant_t
            {
                u32 resolution[2];
                u32 grid_size[2];
                u32 light_index_capacity;
                u32 light_count;
                u32 directional_light_count;
                f32 slice_scale;
                f32 slice_inverse_scale;
                f32 exposure;
                f32 output_to_render_scale[2];
            };
        }


        // ==================================================
        // light preparation
        // ==================================================
        namespace light_preparation
        {
            constexpr u32 idx = 4;

            constexpr u32 descriptor_count = 3;

            constexpr u32 frame_data_descriptor_idx = 0;
            constexpr u32 preparation_data_descriptor_idx = 1;
            constexpr u32 light_data_descriptor_idx = 2;

            struct push_constant_t
            {
                u32 light_count;
            };
        }


        // ==================================================
        // light culling
        // ==================================================
        namespace light_culling
        {
            constexpr u32 idx = 5;

            constexpr u32 descriptor_count = 3;

            constexpr u32 frame_data_descriptor_idx = 0;
            constexpr u32 light_preparation_data_descriptor_idx = 1;
            constexpr u32 light_data_descriptor_idx = 2;

            struct push_constant_t
            {
                u32 resolution[2];
                u32 grid_size[2];
                u32 light_index_capacity;
                u32 light_count;
                u32 directional_light_count;
                f32 slice_scale;
                f32 slice_inverse_scale;
            };
        }
    }


    union pipeline_layout_t
    {
        struct
        {
            VkPipelineLayout draw_ui;
            VkPipelineLayout mesh_culling;
            VkPipelineLayout draw_mesh;
            VkPipelineLayout light_accumulator;
            VkPipelineLayout light_preparation;
            VkPipelineLayout light_culling;
        };

        VkPipelineLayout array[pipeline_layout::count];
    };
}


// ==================================================
// descriptor set layout functions
// ==================================================
namespace resource::descriptor_set_layout
{
    void initialize();
}


// ==================================================
// pipeline layout functions
// ==================================================
namespace resource::pipeline_layout
{
    void initialize();
}


namespace resource::shader
{
    inline math::vector2_t make_material_threshold_sq(const f32 threshold, const f32 softness)
    {
        const f32 a = threshold * 6.0f;
        const f32 b = (threshold + softness) * 6.0f;
        return {{ a * a, b * b }};
    }
}
