#version 450
#define draw_mesh_pipeline_layout
#define fragment_shader
#include "../type/common.glsl"
#include "../type/frame_uniform.glsl"
#include "../type/material.glsl"


layout(location = 0) in flat uint in_material_idx;


void main()
{
    set_color_attachment(vec4(0.0, 0.0, 0.0, 1.0));
    set_material_attachment(invalid_material_idx);
}
