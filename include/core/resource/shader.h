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

            union
            {
                u32 packed2;

                struct
                {
                    u16 color_attachment_image_idx;
                    u16 normal_attachment_image_idx;
                };
            };

            union
            {
                u32 packed3;

                struct
                {
                    u16 depth_attachment_image_idx;
                    u16 material_attachment_image_idx;
                };
            };

            union
            {
                u32 packed4;

                struct
                {
                    u16 mraos_attachment_image_idx;
                    u16 ___pad0;
                };
            };

            u32 _pad0;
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
            directional = 1,
            point = 2,
            spot = 3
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
    // descriptor set layout
    // ==================================================
    namespace descriptor_set_layout
    {
        constexpr u32 count = 6;


        // ==================================================
        // frame data
        // ==================================================
        namespace frame_data
        {
            constexpr u32 idx = 0;

            constexpr u32 uniform_binding_idx = 0;
            constexpr u32 materials_ssbo_binding_idx = 1;
            constexpr u32 lights_ssbo_binding_idx = 2;

            constexpr u32 uniform_buffer_count = 1;
            constexpr u32 sampler_count = 0;
            constexpr u32 sampled_image_count = 0;
            constexpr u32 storage_buffer_count = 2;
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

            constexpr u32 uniform_buffer_count = 0;
            constexpr u32 sampler_count = 0;
            constexpr u32 sampled_image_count = 0;
            constexpr u32 storage_buffer_count = 1;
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
        };

        VkDescriptorSetLayout array[descriptor_set_layout::count];
    };
    static_assert(offsetof(descriptor_set_layout_t, array[descriptor_set_layout::frame_data::idx]) == offsetof(descriptor_set_layout_t, frame_data));
    static_assert(offsetof(descriptor_set_layout_t, array[descriptor_set_layout::mesh_data::idx]) == offsetof(descriptor_set_layout_t, mesh_data));
    static_assert(offsetof(descriptor_set_layout_t, array[descriptor_set_layout::mesh_cull_data::idx]) == offsetof(descriptor_set_layout_t, mesh_cull_data));
    static_assert(offsetof(descriptor_set_layout_t, array[descriptor_set_layout::ui_data::idx]) == offsetof(descriptor_set_layout_t, ui_data));
    static_assert(offsetof(descriptor_set_layout_t, array[descriptor_set_layout::image_data::idx]) == offsetof(descriptor_set_layout_t, image_data));
    static_assert(offsetof(descriptor_set_layout_t, array[descriptor_set_layout::light_preparation::idx]) == offsetof(descriptor_set_layout_t, light_preparation_data));


    // ==================================================
    // pipeline layout
    // ==================================================
    namespace pipeline_layout
    {
        constexpr u32 count = 5;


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
        }


        // ==================================================
        // cull mesh
        // ==================================================
        namespace cull_mesh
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
        }


        // ==================================================
        // draw mesh
        // ==================================================
        namespace post_process
        {
            constexpr u32 idx = 3;

            constexpr u32 descriptor_count = 2;

            constexpr u32 frame_data_descriptor_idx = 0;
            constexpr u32 image_data_descriptor_idx = 1;

            struct push_constant_t
            {
                union
                {
                    struct
                    {
                        f32 exposure;
                    } post_process;
                };
            };
        }


        // ==================================================
        // light preparation
        // ==================================================
        namespace light_preparation
        {
            constexpr u32 idx = 4;

            constexpr u32 descriptor_count = 2;

            constexpr u32 frame_data_descriptor_idx = 0;
            constexpr u32 preparation_data_descriptor_idx = 1;

            struct push_constant_t
            {
                u32 light_count;
            };
        }
    }


    union pipeline_layout_t
    {
        struct
        {
            VkPipelineLayout draw_ui;
            VkPipelineLayout cull_mesh;
            VkPipelineLayout draw_mesh;
            VkPipelineLayout post_process;
            VkPipelineLayout light_preparation;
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
