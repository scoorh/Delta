#version 450
#define draw_mesh_pipeline_layout
#include "../type/common.glsl"
#include "../type/mesh.glsl"
#include "../type/mesh_instance.glsl"
#include "../type/frame_uniform.glsl"


layout(location = 0) out uint out_material_idx;
layout(location = 1) out uint out_interaction_id;
layout(location = 2) out vec3 out_world_position;
layout(location = 3) out vec3 out_world_normal;
layout(location = 4) out vec3 out_view_normal;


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

    gl_Position = view_projection_matrix() * vec4(world_position, 1.0);

    out_world_position = world_position;
    out_world_normal = world_normal;
    out_view_normal = mat3(view_matrix()) * world_normal;
    out_material_idx = mesh_material_idx(instance_idx);
    out_interaction_id = mesh_interaction_id(instance_idx);
}
