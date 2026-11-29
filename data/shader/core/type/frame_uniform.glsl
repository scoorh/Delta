#ifndef FRAME_UNIFORM_GLSL
#define FRAME_UNIFORM_GLSL


layout(std140, set = FRAME_UNIFORM_SET, binding = FRAME_UNIFORM_BINDING)
uniform FRAME_UNIFORM_ACCESS frame_uniform_t
{
    mat4 view;
    mat4 projection;
    mat4 view_projection;
    mat4 inverse_projection;
    vec4 packed0;
    vec4 camera_position;
    vec4 packed1;
} frame_uniform;


mat4 view_matrix() { return frame_uniform.view; }
mat4 projection_matrix() { return frame_uniform.projection; }
mat4 inverse_projection_matrix() { return frame_uniform.inverse_projection; }
mat4 view_projection_matrix() { return frame_uniform.view_projection; }
vec2 viewport_size() { return frame_uniform.packed0.xy; }
float viewport_width() { return frame_uniform.packed0.x; }
float viewport_height() { return frame_uniform.packed0.y; }
vec2 ndc_scale() { return frame_uniform.packed0.zw; }
float ndc_scale_width() { return frame_uniform.packed0.z; }
float ndc_scale_height() { return frame_uniform.packed0.w; }
vec3 camera_position() { return frame_uniform.camera_position.xyz; }
float camera_near_z() { return frame_uniform.packed1.x; }
float camera_far_z() { return frame_uniform.packed1.y; }
float camera_depth_mul() { return frame_uniform.inverse_projection[2][3]; }
float camera_depth_add() { return frame_uniform.inverse_projection[3][3]; }


vec2 pixel_to_ndc(vec2 pixel)
{
    return pixel * ndc_scale() - 1.0;
}


float linearize_depth(float depth)
{
    return camera_near_z() / depth;
}


vec3 reconstruct_view_ray(vec2 pixel, float depth)
{
    vec2 ndc = pixel_to_ndc(pixel);

    return vec3(
        ndc.x * inverse_projection_matrix()[0][0],
        ndc.y * inverse_projection_matrix()[1][1],
        1.0
    );
}


vec3 reconstruct_view_position(vec2 pixel, float depth)
{
    vec2 ndc = pixel_to_ndc(pixel);

    vec3 ray = vec3(
        ndc.x * inverse_projection_matrix()[0][0],
        ndc.y * inverse_projection_matrix()[1][1],
        1.0
    );

    return ray * linearize_depth(depth);
}


#endif