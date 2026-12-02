#version 450
#define draw_ui_pipeline_layout
#define fragment_shader
#include "../type/common.glsl"


layout(location = 0) in flat uint in_material_idx;
layout(location = 1) in flat uint in_interaction_id;


void main()
{
    set_color_attachment(vec4(1.0, 0.0, 0.0, 1.0));
    set_interaction_attachment(in_interaction_id);
}
