#ifndef mesh_glsl
#define mesh_glsl


#ifdef mesh_vertex_ssbo_set
struct mesh_position_vertex_t
{
    float x;
    float y;
    float z;
};


struct mesh_attribute_vertex_t
{
    uint octahedral_normal;
    uint uv;
};


layout(std430, set = mesh_vertex_ssbo_set, binding = mesh_vertex_ssbo_binding)
mesh_vertex_ssbo_access buffer mesh_position_ssbo_t
{
    mesh_position_vertex_t vertices[];
} mesh_position_buffers[];


layout(std430, set = mesh_vertex_ssbo_set, binding = mesh_vertex_ssbo_binding)
mesh_vertex_ssbo_access buffer mesh_attribute_ssbo_t
{
    mesh_attribute_vertex_t vertices[];
} mesh_attribute_buffers[];


vec3 local_position_vec3(uint ssbo_idx, int vertex_idx)
{
    mesh_position_vertex_t vertex = mesh_position_buffers[ssbo_idx].vertices[vertex_idx];
    return vec3(vertex.x, vertex.y, vertex.z);
}


vec3 local_normal_vec3(uint ssbo_idx, int vertex_idx)
{
    uint packed_normal = mesh_attribute_buffers[ssbo_idx].vertices[vertex_idx].octahedral_normal;
    return decode_octahedral_normal(unpackSnorm2x16(packed_normal));
}


vec2 local_uv_vec2(uint ssbo_idx, int vertex_idx)
{
    uint packed_uv = mesh_attribute_buffers[ssbo_idx].vertices[vertex_idx].uv;
    return unpackSnorm2x16(packed_uv);
}
#endif


struct mesh_instance_index_t
{
    uint index;
};

layout(std430, set = mesh_instance_index_ssbo_set, binding = mesh_instance_index_ssbo_binding)
mesh_instance_index_ssbo_access buffer mesh_instance_index_ssbo_t
{
    mesh_instance_index_t mesh_instance_indices[];
};


#ifdef mesh_indirect_draw_cmd_ssbo_set
struct mesh_indirect_draw_cmd_data_t
{
    uint initial_instance_count;
};

layout(std430, set = mesh_indirect_draw_cmd_data_ssbo_set, binding = mesh_indirect_draw_cmd_data_ssbo_binding)
mesh_indirect_draw_cmd_data_ssbo_access buffer mesh_indirect_draw_cmd_data_ssbo_t
{
    mesh_indirect_draw_cmd_data_t mesh_indirect_draw_cmd_data[];
};


struct mesh_indirect_draw_cmd_t
{
    uint index_count;
    uint instance_count;
    uint first_index;
    uint vertex_offset;
    uint first_instance;
};

layout(std430, set = mesh_indirect_draw_cmd_ssbo_set, binding = mesh_indirect_draw_cmd_ssbo_binding)
mesh_indirect_draw_cmd_ssbo_access buffer mesh_indirect_draw_cmd_ssbo_t
{
    mesh_indirect_draw_cmd_t mesh_indirect_draw_cmds[];
};
#endif


#endif
