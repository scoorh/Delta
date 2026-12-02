#version 450
#define draw_mesh_pipeline_layout
#include "../type/common.glsl"
#include "../type/mesh.glsl"
#include "../type/mesh_instance.glsl"
#include "../type/frame_uniform.glsl"


layout(location = 0) out uint out_material_idx;


out gl_PerVertex
{
	vec4 gl_Position;
};


void main()
{
    uint instance_idx = mesh_instance_indices[gl_InstanceIndex].index;
    uint position_ssbo_idx = vertex_position_ssbo_idx(instance_idx);
    uint attribute_ssbo_idx = vertex_attribute_ssbo_idx(instance_idx);

    vec4 position = vec4(local_position_vec3(position_ssbo_idx, gl_VertexIndex), 1.0);
    vec3 normal = local_normal_vec3(attribute_ssbo_idx, gl_VertexIndex);

    vec3 world_position = mesh_world_position(instance_idx, position);
    vec3 world_normal = mesh_world_normal(instance_idx, normal);

    vec4 view_position = view_matrix() * vec4(world_position, 1.0);
    vec3 view_normal = mat3(view_matrix()) * world_normal;

    vec4 clip_position = projection_matrix() * view_position;

    vec2 ndc_direction = vec2(
        projection_matrix()[0][0] * (view_normal.x * view_position.z - view_position.x * view_normal.z),
        projection_matrix()[1][1] * (view_normal.y * view_position.z - view_position.y * view_normal.z)
    );

    vec2 pixel_direction = ndc_direction * viewport_size();

    float len_sq = dot(pixel_direction, pixel_direction);
    pixel_direction *= inversesqrt(max(len_sq, 1e-10));

    vec2 ndc_offset = pixel_direction * mesh_outline_pixel_size(instance_idx) * ndc_scale();

    clip_position.xy += ndc_offset * clip_position.w;

    gl_Position = clip_position;

    out_material_idx = mesh_material_idx(instance_idx);
}
