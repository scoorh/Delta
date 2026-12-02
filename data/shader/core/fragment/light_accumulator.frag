#version 450
#define light_accumulator_pipeline_layout
#define fragment_shader
#include "../type/common.glsl"
#include "../type/frame_uniform.glsl"
#include "../type/material.glsl"
#include "../type/light.glsl"
#include "../type/light_culling.glsl"
#include "../type/image.glsl"


vec3 evaluate_clustered_local_lights(surface_t surface, ivec2 pixel, float depth);
vec3 evaluate_all_local_lights(surface_t surface);
vec3 evaluate_directional_lights(surface_t surface);
vec3 evaluate_local_light(surface_t surface, uint light_idx);
//vec2 outline_line_filter(ivec2 center_pixel, ivec2 image_size, uint center_material_idx);

void debug_output(surface_t surface, ivec2 pixel, float depth);


void main()
{
    ivec2 pixel = min(ivec2(gl_FragCoord.xy * output_to_render_scale), ivec2(resolution) - 1);

    float depth = texel_fetch(depth_attachment_image_idx, pixel).r;
    if (depth == 0.0)
    {
        vec3 color = texel_fetch(color_attachment_image_idx, pixel).rgb;
        set_color_attachment(vec4(color, 1.0));
        return;
    }

    surface_t surface;
    surface.position = reconstruct_position_vs(vec2(pixel) + 0.5, depth);
    surface.view_direction = normalize(-surface.position);
    surface.normal = decode_octahedral_normal(texel_fetch(normal_attachment_image_idx, pixel).rg);
    surface.albedo = texel_fetch(color_attachment_image_idx, pixel).rgb;
    vec4 mraos = texel_fetch(mraos_attachment_image_idx, pixel).rgba;
    surface.metallic = mraos.r;
    surface.roughness = clamp(mraos.g, min_roughness, 1.0);
    surface.ao = mraos.b;
    surface.specular = mraos.a;
    surface.roughness2 = surface.roughness * surface.roughness;
    surface.roughness4 = surface.roughness2 * surface.roughness2;
    surface.specular_mul = 0.5 * inverse_pi * surface.roughness4;
    surface.F0 = mix(vec3(0.08 * surface.specular), surface.albedo, surface.metallic);
    surface.diffuse_color = surface.albedo * (1.0 - surface.metallic) * inverse_pi;
    surface.NoV = clamp(dot(surface.normal, surface.view_direction), 0.0, 1.0);
    surface.visibility_mad = vec2(2.0 * surface.NoV * (1.0 - surface.roughness2) + surface.roughness2, surface.NoV * surface.roughness2);

    vec3 direct = evaluate_directional_lights(surface) + evaluate_clustered_local_lights(surface, pixel, depth);
    vec3 ambient = surface.albedo * (1.0 - surface.metallic) * surface.ao * 0.03;
    vec3 hdr_color = direct + ambient;
    hdr_color *= exp2(hdr_exposure);
    vec3 ldr_color = aces_tonemap(hdr_color);

    set_color_attachment(vec4(ldr_color, 1.0));


    debug_output(surface, pixel, depth);


    /*
    uint material_idx = utexel_fetch(material_attachment_image_idx, pixel).r;


    if (material_idx != invalid_material_idx)
    {
        vec2 outline_line = outline_line_filter(pixel, image_size, material_idx);
        out_color = mix(ldr_color, outline_color_vec4(material_idx).rgb, max(outline_line.x, outline_line.y));
    }
    */
}


void debug_output(surface_t surface, ivec2 pixel, float depth)
{
#if light_accumulator_debug == 1
    uint cluster_idx = fragment_light_cluster_index(vec2(pixel), depth);
    light_cluster_t cluster = light_clusters[cluster_idx];
    if (cluster.offset == invalid_light_offset)
    {
        set_color_attachment(vec4(1.0, 0.0, 1.0, 1.0));
        return;
    }

    const vec3 light_accumulator_debug_colors[] = vec3[](
        vec3(0.0, 0.0, 0.0),
        vec3(0.0, 0.0, 1.0),
        vec3(0.0, 1.0, 1.0),
        vec3(0.0, 1.0, 0.0),
        vec3(1.0, 1.0, 0.0),
        vec3(1.0, 0.5, 0.0),
        vec3(1.0, 0.0, 0.0),
        vec3(1.0, 1.0, 1.0)
    );
    uint last_color = uint(light_accumulator_debug_colors.length() - 1);
    set_color_attachment(vec4(light_accumulator_debug_colors[min(cluster.count, last_color)], 1.0));


    vec3 clustered = evaluate_clustered_local_lights(surface, pixel, depth);
    vec3 brute_force = evaluate_all_local_lights(surface);

    vec3 difference = abs(clustered - brute_force);

    bool mismatch = any(greaterThan(
        difference,
        vec3(0.001)
    ));

    if (mismatch)
    {
        set_color_attachment(
            mismatch
                ? vec4(0.25, 0.25, 0.0, 1.0)
                : vec4(0.0, 0.25, 0.25, 1.0)
        );
        return;
    }

    vec3 error = abs(clustered - brute_force);
    vec3 tolerance = vec3(0.0001) + abs(brute_force) * 0.001;
    bool valid = all(lessThanEqual(error, tolerance));
    set_color_attachment(
        valid
            ? vec4(0.0, 1.0, 0.0, 1.0)
            : vec4(1.0, 0.0, 0.0, 1.0)
    );
#endif
}


vec3 evaluate_local_light(surface_t surface, uint light_idx)
{
    light_t light = lights[light_idx];
    switch (light.type)
    {
        case point_light_type:
            return evaluate_point_light(surface, light);
        case spot_light_type:
            return evaluate_spot_light(surface, light);
    }
    return vec3(0.0);
}


vec3 evaluate_directional_lights(surface_t surface)
{
    vec3 result = vec3(0.0);
    for (uint i = 0u; i < directional_light_count; ++i)
    {
        result += evaluate_directional_light(surface, lights[i]);
    }
    return result;
}


vec3 evaluate_all_local_lights(surface_t surface)
{
    vec3 result = vec3(0.0);
    for (uint i = directional_light_count; i < light_count; ++i)
    {
        result += evaluate_local_light(surface, i);
    }
    return result;
}


vec3 evaluate_clustered_local_lights(surface_t surface, ivec2 pixel, float depth)
{
    uint cluster_idx = fragment_light_cluster_index(vec2(pixel), depth);

    light_cluster_t cluster = light_clusters[cluster_idx];
    if (cluster.offset == invalid_light_offset)
    {
        return evaluate_all_local_lights(surface);
    }

    vec3 result = vec3(0.0);
    for (uint i = 0u; i < cluster.count; ++i)
    {
        uint light_idx = light_indices[cluster.offset + i];
        result += evaluate_local_light(surface, light_idx);
    }
    return result;
}




/*
bool owns_material_edge(uint center_group, uint center_priority, uint neighbor_material_idx)
{
    if (neighbor_material_idx == invalid_material_idx)
        return true;

    uint neighbor_group = outline_group(neighbor_material_idx);
    uint neighbor_priority = outline_priority(neighbor_material_idx);

    return
        center_group != neighbor_group &&
        (
            center_priority > neighbor_priority ||
            (
                center_priority == neighbor_priority &&
                center_group > neighbor_group
            )
        );
}


vec2 outline_line_filter(ivec2 center_pixel, ivec2 image_size, uint center_material_idx)
{
    ivec2 lo = max(center_pixel - 1, ivec2(0));
    ivec2 hi = min(center_pixel + 1, image_size);


    float depth_line = 0.0;
    float depth_discontinuity = 0.0;
    float material_line = 0.0;


    if (outline_depth_threshold_sq(center_material_idx).x > 0.0)
    {
        float c = texel_fetch(depth_buffer_image_idx, center_pixel).r;

        float l = texel_fetch(depth_buffer_image_idx, ivec2(lo.x, center_pixel.y)).r;
        float r = texel_fetch(depth_buffer_image_idx, ivec2(hi.x, center_pixel.y)).r;
        float t = texel_fetch(depth_buffer_image_idx, ivec2(center_pixel.x, lo.y)).r;
        float b = texel_fetch(depth_buffer_image_idx, ivec2(center_pixel.x, hi.y)).r;

        float tl = texel_fetch(depth_buffer_image_idx, ivec2(lo.x, lo.y)).r;
        float tr = texel_fetch(depth_buffer_image_idx, ivec2(hi.x, lo.y)).r;
        float bl = texel_fetch(depth_buffer_image_idx, ivec2(lo.x, hi.y)).r;
        float br = texel_fetch(depth_buffer_image_idx, ivec2(hi.x, hi.y)).r;

        float axial = (l - c) + (r - c) + (t - c) + (b - c);
        float diagonal = (tl - c) + (tr - c) + (bl - c) + (br - c);
        float lap = fma(axial, 4.0, diagonal);

        float depth_edge = -lap / max(c, camera_near_z * 1e-6);
        float foreground_edge = max(depth_edge, 0.0);

        foreground_edge *= foreground_edge;
        depth_edge *= depth_edge;

        vec2 threshold_sq = outline_depth_threshold_sq(center_material_idx);

        depth_line = smoothstep(threshold_sq.x, threshold_sq.y, foreground_edge);
        depth_discontinuity = smoothstep(threshold_sq.x, threshold_sq.y, depth_edge);
    }


    if (outline_group(center_material_idx) != 0)
    {
        uint ml = texel_fetch_u(material_buffer_image_idx, ivec2(lo.x, center_pixel.y)).r;
        uint mr = texel_fetch_u(material_buffer_image_idx, ivec2(hi.x, center_pixel.y)).r;
        uint mt = texel_fetch_u(material_buffer_image_idx, ivec2(center_pixel.x, lo.y)).r;
        uint mb = texel_fetch_u(material_buffer_image_idx, ivec2(center_pixel.x, hi.y)).r;
        uint mdiff = (ml ^ center_material_idx) | (mr ^ center_material_idx) |  (mt ^ center_material_idx) | (mb ^ center_material_idx);
        bool material_edge = mdiff != 0u;

        if (material_edge)
        {
            uint center_group = outline_group(center_material_idx);
            uint center_priority = outline_priority(center_material_idx);

            material_edge =
                    owns_material_edge(center_group, center_priority, ml) ||
                    owns_material_edge(center_group, center_priority, mr) ||
                    owns_material_edge(center_group, center_priority, mt) ||
                    owns_material_edge(center_group, center_priority, mb);
        }

        material_line = float(material_edge) * (1.0 - depth_discontinuity);
    }


    return vec2(depth_line, material_line);
}
*/
