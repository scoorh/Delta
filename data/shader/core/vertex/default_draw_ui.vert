#version 450
#define draw_ui_pipeline_layout
#include "../type/common.glsl"
#include "../type/frame_uniform.glsl"
#include "../type/ui_instance.glsl"


layout(location = 0) out uint out_material_idx;
layout(location = 1) out uint out_interaction_id;


out gl_PerVertex
{
	vec4 gl_Position;
};


void main()
{
    vec2 ndc =
            (ui_position(gl_InstanceIndex) + ui_size(gl_InstanceIndex) *
            (vec2(gl_VertexIndex & 1, (gl_VertexIndex >> 1) & 1) - 0.5))
            * ndc_scale();

    out_interaction_id = ui_interaction_id(gl_InstanceIndex);

    gl_Position = vec4(ndc.x - 1.0, ndc.y - 1.0, 0.5, 1.0);
}
