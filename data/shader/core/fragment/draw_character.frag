#version 450
#define draw_mesh_pipeline_layout
#define fragment_shader
#include "../type/common.glsl"
#include "../type/frame_uniform.glsl"
#include "../type/material.glsl"


layout(location = 0) flat in uint in_material_idx;
layout(location = 1) flat in uint in_interaction_id;
layout(location = 2) in vec3 in_world_position;
layout(location = 3) in vec3 in_world_normal;
layout(location = 4) in vec3 in_view_normal;


void main()
{
    set_color_attachment(vec4(material_color(in_material_idx).rgb, 1.0));
    set_mraos_attachment(vec4(0.0, 0.0, 0.0, 0.5));
    set_material_attachment(in_material_idx);
    set_view_normal_attachment(normalize(in_view_normal));
    set_interaction_attachment(in_interaction_id);
}
