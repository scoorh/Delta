#ifndef ui_instance_glsl
#define ui_instance_glsl


struct ui_instance_t
{
    vec4 position_and_size;
    uint interaction;
};


layout(std430, set = ui_instance_ssbo_set, binding = ui_instance_ssbo_binding)
ui_instance_ssbo_access buffer ui_instance_ssbo_t
{
    ui_instance_t ui_instances[];
};


vec2 ui_position(uint i) { return ui_instances[i].position_and_size.xy; }
vec2 ui_size(uint i) { return ui_instances[i].position_and_size.zw; }
uint ui_interaction_id(uint i) { return ui_instances[i].interaction & 0xffffu; }


#endif
