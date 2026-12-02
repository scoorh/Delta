#ifndef mesh_instance_glsl
#define mesh_instance_glsl


struct mesh_instance_t
{
    vec4 world_row_x;
    vec4 world_row_y;
    vec4 world_row_z;
    uint vertex_buffer_indices;
    uint material_and_interaction;
    uint outline;
    uint _pad;
};


layout(std430, set = mesh_instance_ssbo_set, binding = mesh_instance_ssbo_binding)
mesh_instance_ssbo_access buffer mesh_instance_ssbo_t
{
    mesh_instance_t mesh_instances[];
};


uint vertex_position_ssbo_idx(uint i) { return mesh_instances[i].vertex_buffer_indices & 0xffffu; }
uint vertex_attribute_ssbo_idx(uint i) { return mesh_instances[i].vertex_buffer_indices >> 16; }
uint mesh_material_idx(uint i) { return mesh_instances[i].material_and_interaction & 0xffffu; }
uint mesh_interaction_id(uint i) { return mesh_instances[i].material_and_interaction >> 16; }
uint mesh_outline_pixel_size(uint i) { return mesh_instances[i].outline & 0xffu; }


vec3 mesh_world_position(uint i, vec4 position)
{
    return vec3(dot(mesh_instances[i].world_row_x, position),
                dot(mesh_instances[i].world_row_y, position),
                dot(mesh_instances[i].world_row_z, position));
}


vec3 mesh_world_normal(uint i, vec3 normal)
{
    return vec3(dot(mesh_instances[i].world_row_x.xyz, normal),
                dot(mesh_instances[i].world_row_y.xyz, normal),
                dot(mesh_instances[i].world_row_z.xyz, normal));
}


#endif
