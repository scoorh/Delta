#ifndef helper_glsl
#define helper_glsl


#ifndef _extensions_
#extension GL_ARB_separate_shader_objects : enable
#extension GL_EXT_nonuniform_qualifier : enable
#extension GL_EXT_samplerless_texture_functions : require
#define _extensions_
#endif


#include "shader_constants.glsl"

const float pi = 3.14159265358979323846;
const float inverse_pi = 0.31830988618379067154;

#if defined(draw_mesh_pipeline_layout)
#define frame_uniform_set pipeline_layout_draw_mesh_frame_data_descriptor_idx
#define frame_uniform_binding descriptor_set_layout_frame_data_uniform_binding_idx
#define frame_uniform_access readonly
#define material_ssbo_set pipeline_layout_draw_mesh_frame_data_descriptor_idx
#define material_ssbo_binding descriptor_set_layout_frame_data_materials_ssbo_binding_idx
#define material_ssbo_access readonly
#define mesh_vertex_ssbo_set pipeline_layout_draw_mesh_mesh_data_descriptor_idx
#define mesh_vertex_ssbo_binding descriptor_set_layout_mesh_data_vertex_ssbo_array_binding_idx
#define mesh_vertex_ssbo_access readonly
#define mesh_instance_ssbo_set pipeline_layout_draw_mesh_mesh_data_descriptor_idx
#define mesh_instance_ssbo_binding descriptor_set_layout_mesh_data_instances_ssbo_binding_idx
#define mesh_instance_ssbo_access readonly
#define mesh_instance_index_ssbo_set pipeline_layout_draw_mesh_mesh_data_descriptor_idx
#define mesh_instance_index_ssbo_binding descriptor_set_layout_mesh_data_instance_indices_ssbo_binding_idx
#define mesh_instance_index_ssbo_access readonly
#define sampled_image_array_set pipeline_layout_draw_mesh_image_data_descriptor_idx
#define sampled_image_array_binding descriptor_set_layout_image_data_sampled_images_binding_idx
#define sampler_array_set pipeline_layout_draw_mesh_image_data_descriptor_idx
#define sampler_array_binding descriptor_set_layout_image_data_samplers_binding_idx

#elif defined(draw_ui_pipeline_layout)
#define frame_uniform_set pipeline_layout_draw_ui_frame_data_descriptor_idx
#define frame_uniform_binding descriptor_set_layout_frame_data_uniform_binding_idx
#define frame_uniform_access readonly
#define material_ssbo_set pipeline_layout_draw_ui_frame_data_descriptor_idx
#define material_ssbo_binding descriptor_set_layout_frame_data_materials_ssbo_binding_idx
#define material_ssbo_access readonly
#define ui_instance_ssbo_set pipeline_layout_draw_ui_ui_data_descriptor_idx
#define ui_instance_ssbo_binding descriptor_set_layout_ui_data_instances_ssbo_binding_idx
#define ui_instance_ssbo_access readonly
#define sampled_image_array_set pipeline_layout_draw_ui_image_data_descriptor_idx
#define sampled_image_array_binding descriptor_set_layout_image_data_sampled_images_binding_idx
#define sampler_array_set pipeline_layout_draw_ui_image_data_descriptor_idx
#define sampler_array_binding descriptor_set_layout_image_data_samplers_binding_idx

#elif defined(cull_mesh_pipeline_layout)
#define frame_uniform_set pipeline_layout_mesh_culling_frame_data_descriptor_idx
#define frame_uniform_binding descriptor_set_layout_frame_data_uniform_binding_idx
#define frame_uniform_access readonly
#define mesh_instance_ssbo_set pipeline_layout_mesh_culling_mesh_cull_data_descriptor_idx
#define mesh_instance_ssbo_binding descriptor_set_layout_mesh_cull_data_instances_ssbo_binding_idx
#define mesh_instance_ssbo_access readonly
#define mesh_instance_index_ssbo_set pipeline_layout_mesh_culling_mesh_cull_data_descriptor_idx
#define mesh_instance_index_ssbo_binding descriptor_set_layout_mesh_cull_data_instance_indices_ssbo_binding_idx
#define mesh_instance_index_ssbo_access writeonly
#define mesh_indirect_draw_cmd_data_ssbo_set pipeline_layout_mesh_culling_mesh_cull_data_descriptor_idx
#define mesh_indirect_draw_cmd_data_ssbo_binding descriptor_set_layout_mesh_cull_data_indirect_draw_cmd_data_ssbo_binding_idx
#define mesh_indirect_draw_cmd_data_ssbo_access readonly
#define mesh_indirect_draw_cmd_ssbo_set pipeline_layout_mesh_culling_mesh_cull_data_descriptor_idx
#define mesh_indirect_draw_cmd_ssbo_binding descriptor_set_layout_mesh_cull_data_indirect_draw_cmd_ssbo_binding_idx
#define mesh_indirect_draw_cmd_ssbo_access

#elif defined(light_accumulator_pipeline_layout)
#define frame_uniform_set pipeline_layout_light_accumulator_frame_data_descriptor_idx
#define frame_uniform_binding descriptor_set_layout_frame_data_uniform_binding_idx
#define frame_uniform_access readonly
#define material_ssbo_set pipeline_layout_light_accumulator_frame_data_descriptor_idx
#define material_ssbo_binding descriptor_set_layout_frame_data_materials_ssbo_binding_idx
#define material_ssbo_access readonly
#define sampled_image_array_set pipeline_layout_light_accumulator_image_data_descriptor_idx
#define sampled_image_array_binding descriptor_set_layout_image_data_sampled_images_binding_idx
#define sampler_array_set pipeline_layout_light_accumulator_image_data_descriptor_idx
#define sampler_array_binding descriptor_set_layout_image_data_samplers_binding_idx
#define light_ssbo_set pipeline_layout_light_accumulator_light_data_descriptor_idx
#define light_ssbo_binding descriptor_set_layout_light_data_lights_ssbo_binding_idx
#define light_ssbo_access readonly
#define light_cluster_ssbo_set pipeline_layout_light_accumulator_light_data_descriptor_idx
#define light_cluster_ssbo_binding descriptor_set_layout_light_data_clusters_ssbo_binding_idx
#define light_cluster_ssbo_access readonly
#define light_index_ssbo_set pipeline_layout_light_accumulator_light_data_descriptor_idx
#define light_index_ssbo_binding descriptor_set_layout_light_data_index_ssbo_binding_idx
#define light_index_ssbo_access readonly

#elif defined(light_preparation_pipeline_layout)
#define frame_uniform_set pipeline_layout_light_preparation_frame_data_descriptor_idx
#define frame_uniform_binding descriptor_set_layout_frame_data_uniform_binding_idx
#define frame_uniform_access readonly
#define light_ssbo_set pipeline_layout_light_preparation_light_data_descriptor_idx
#define light_ssbo_binding descriptor_set_layout_light_data_lights_ssbo_binding_idx
#define light_ssbo_access
#define light_ssbo_writable
#define light_data_ssbo_set pipeline_layout_light_preparation_preparation_data_descriptor_idx
#define light_data_ssbo_binding descriptor_set_layout_light_preparation_light_data_ssbo_binding_idx
#define light_data_ssbo_access readonly

#elif defined(light_culling_pipeline_layout)
#define frame_uniform_set pipeline_layout_light_culling_frame_data_descriptor_idx
#define frame_uniform_binding descriptor_set_layout_frame_data_uniform_binding_idx
#define frame_uniform_access readonly
#define light_ssbo_set pipeline_layout_light_culling_light_data_descriptor_idx
#define light_ssbo_binding descriptor_set_layout_light_data_lights_ssbo_binding_idx
#define light_ssbo_access readonly
#define light_tile_mask_ssbo_set pipeline_layout_light_culling_light_preparation_data_descriptor_idx
#define light_tile_mask_ssbo_binding descriptor_set_layout_light_preparation_tile_mask_ssbo_binding_idx
#define light_slice_mask_ssbo_set pipeline_layout_light_culling_light_preparation_data_descriptor_idx
#define light_slice_mask_ssbo_binding descriptor_set_layout_light_preparation_slice_mask_ssbo_binding_idx
#if defined(light_cluster_compaction)
#define light_tile_mask_ssbo_access readonly
#define light_slice_mask_ssbo_access readonly
#define light_cluster_ssbo_set pipeline_layout_light_culling_light_data_descriptor_idx
#define light_cluster_ssbo_binding descriptor_set_layout_light_data_clusters_ssbo_binding_idx
#define light_cluster_ssbo_access writeonly
#define light_index_ssbo_set pipeline_layout_light_culling_light_data_descriptor_idx
#define light_index_ssbo_binding descriptor_set_layout_light_data_index_ssbo_binding_idx
#define light_index_ssbo_access writeonly
#define light_index_counter_ssbo_set pipeline_layout_light_culling_light_preparation_data_descriptor_idx
#define light_index_counter_ssbo_binding descriptor_set_layout_light_preparation_index_counter_ssbo_binding_idx
#define light_index_counter_ssbo_access
#else
#define light_tile_mask_ssbo_access writeonly
#define light_slice_mask_ssbo_access writeonly
#endif
#endif


vec2 encode_octahedral_normal(vec3 normal);
vec3 decode_octahedral_normal(vec2 encoded);


#if defined(draw_mesh_pipeline_layout) && defined(fragment_shader)
layout(location = pipeline_layout_draw_mesh_color_attachment_idx) out vec4 out_color_attachment;
layout(location = pipeline_layout_draw_mesh_mraos_attachment_idx) out vec4 out_mraos_attachment;
layout(location = pipeline_layout_draw_mesh_material_attachment_idx) out uint out_material_attachment;
layout(location = pipeline_layout_draw_mesh_normal_attachment_idx) out vec2 out_view_normal_attachment;
layout(location = pipeline_layout_draw_mesh_interaction_attachment_idx) out uint out_interaction_attachment;

void set_color_attachment(vec4 c) { out_color_attachment = c; }
void set_mraos_attachment(vec4 c) { out_mraos_attachment = c; }
void set_material_attachment(uint c) { out_material_attachment = c; }
void set_view_normal_attachment(vec3 c) { out_view_normal_attachment = encode_octahedral_normal(c); }
void set_interaction_attachment(uint c) { out_interaction_attachment = c; }
#endif


#if defined(draw_ui_pipeline_layout) && defined(fragment_shader)
layout(location = pipeline_layout_draw_ui_color_attachment_idx) out vec4 out_color_attachment;
layout(location = pipeline_layout_draw_ui_mraos_attachment_idx) out vec4 out_mraos_attachment;
layout(location = pipeline_layout_draw_ui_material_attachment_idx) out uint out_material_attachment;
layout(location = pipeline_layout_draw_ui_normal_attachment_idx) out vec2 out_view_normal_attachment;
layout(location = pipeline_layout_draw_ui_interaction_attachment_idx) out uint out_interaction_attachment;

void set_color_attachment(vec4 c) { out_color_attachment = c; }
void set_mraos_attachment(vec4 c) { out_mraos_attachment = c; }
void set_material_attachment(uint c) { out_material_attachment = c; }
void set_view_normal_attachment(vec3 c) { out_view_normal_attachment = encode_octahedral_normal(c); }
void set_interaction_attachment(uint c) { out_interaction_attachment = c; }
#endif


#if defined(light_accumulator_pipeline_layout) && defined(fragment_shader)
layout(location = pipeline_layout_light_accumulator_color_attachment_idx) out vec4 out_color_attachment;

void set_color_attachment(vec4 c) { out_color_attachment = c; }
#endif


vec2 encode_octahedral_normal(vec3 normal)
{
    normal /= abs(normal.x) + abs(normal.y) + abs(normal.z);
    vec2 p = normal.xy;
    vec2 folded = (1.0 - abs(p.yx)) * mix(vec2(-1.0), vec2(1.0), greaterThanEqual(p, vec2(0.0)));
    return mix(p, folded, float(normal.z < 0.0));
}


vec3 decode_octahedral_normal(vec2 encoded)
{
    vec3 n = vec3(encoded, 1.0 - abs(encoded.x) - abs(encoded.y));
    float t = max(-n.z, 0.0);
    n.xy += mix(vec2(t), vec2(-t), greaterThanEqual(n.xy, vec2(0.0)));
    return normalize(n);
}


float inverse_lerp(float v, float a, float b)
{
    return (v - a) / (b - a);
}


vec3 aces_tonemap(vec3 color)
{
    const float a = 2.51;
    const float b = 0.03;
    const float c = 2.43;
    const float d = 0.59;
    const float e = 0.14;

    return clamp(
        (color * (a * color + b)) /
        (color * (c * color + d) + e),
        0.0,
        1.0
    );
}


ivec2 clamp_pixel(ivec2 p, ivec2 s)
{
    return clamp(p, ivec2(0), s - ivec2(1));
}


bool is_background(float depth)
{
    return depth == 0.0;
}


#endif
