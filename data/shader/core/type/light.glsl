#ifndef LIGHT_GLSL
#define LIGHT_GLSL


#include "common.glsl"


const uint directional_light = 1;
const uint point_light = 2;
const uint spot_light = 3;


struct light_preparation_t
{
    vec3 position_ws;
    float _pad0;
    vec3 direction_ws;
    float _pad1;
};


#ifdef LIGHT_PREPARATION_SSBO_SET
layout(std430, set = LIGHT_PREPARATION_SSBO_SET, binding = LIGHT_PREPARATION_SSBO_BINDING)
buffer LIGHT_PREPARATION_SSBO_ACCESS light_preparationaration_ssbo_t
{
    light_preparation_t light_preparation_data[];
};

vec3 light_position_ws(uint idx) { return light_preparation_data[idx].position_ws; }
vec3 light_direction_ws(uint idx) { return light_preparation_data[idx].direction_ws; }
#endif


struct light_t
{
    vec3 position_vs;
    float radius_sq;
    vec3 direction_vs;
    float inverse_radius_sq;
    vec3 color;
    float intensity;
    float angle_scale;
    float angle_offset;
    uint type;
    uint shadow_idx;
};


layout(std430, set = LIGHT_SSBO_SET, binding = LIGHT_SSBO_BINDING)
buffer LIGHT_SSBO_ACCESS light_ssbo_t
{
    light_t lights[];
};


#ifdef LIGHT_SSBO_WRITABLE
void set_light_position_vs(uint idx, vec3 p) { lights[idx].position_vs = p; }
void set_light_direction_vs(uint idx, vec3 d) { lights[idx].direction_vs = d; }
#endif

vec3 light_position_vs(uint idx) { return lights[idx].position_vs; }
float light_radius_sq(uint idx) { return lights[idx].radius_sq; }
vec3 light_direction_vs(uint idx) { return lights[idx].direction_vs; }
float light_inverse_radius_sq(uint idx) { return lights[idx].inverse_radius_sq; }
vec3 light_color(uint idx) { return lights[idx].color; }
float light_intensity(uint idx) { return lights[idx].intensity; }
float light_angle_scale(uint idx) { return lights[idx].angle_scale; }
float light_angle_offset(uint idx) { return lights[idx].angle_offset; }
uint light_type(uint idx) { return lights[idx].type; }
uint light_shadow_idx(uint idx) { return lights[idx].shadow_idx; }


float distribution_ggx(float NoH, float alpha)
{
    float alpha2 = alpha * alpha;
    float NoH2 = NoH * NoH;
    float d = (1.0 - NoH2) + NoH2 * alpha2;
    return inverse_pi * alpha2 / (d * d);
}


vec3 fresnel_schlick(float VoH, vec3 F0)
{
    float f = 1.0 - VoH;
    float f2 = f * f;
    float f5 = f2 * f2 * f;
    return F0 + (1.0 - F0) * f5;
}


float visibility_smith_ggx(float NoV, float NoL, float roughness)
{
    float alpha = roughness * roughness;
    float alpha2 = alpha * alpha;
    float GGXV = NoL * sqrt(NoV * NoV * (1.0 - alpha2) + alpha2);
    float GGXL = NoV * sqrt(NoL * NoL * (1.0 - alpha2) + alpha2);
    return 0.5 / max(GGXV + GGXL, 1e-6);
}


float visibility_smith_ggx_fast(float NoV, float NoL, float roughness2)
{
    float v = 2.0 * NoV * NoL * (1.0 - roughness2) + roughness2 * (NoV + NoL);
    return 0.5 / max(v, 1e-6);
}


struct surface_t
{
    vec3 position;
    vec3 normal;
    vec3 view_direction;
    vec3 albedo;
    float metallic;
    float roughness;
    float ao;
    float specular;

    vec3 F0;
    vec3 diffuse_color;
    float roughness2;
    float roughness4;
    float NoV;
    float specular_mul;
    vec2 visibility_mad;
};


float distribution_visibility_ggx(surface_t s, float NoH, float NoL)
{
    float NoH2 = NoH * NoH;
    float d = (1.0 - NoH2) + NoH2 * s.roughness4;
    float v = max(fma(NoL, s.visibility_mad.x, s.visibility_mad.y), 1e-6);
    return s.specular_mul / (d * d * v);
}


vec3 evaluate_brdf(surface_t s, vec3 L, vec3 radiance)
{
    float NoL = clamp(dot(s.normal, L), 0.0, 1.0);
    if (NoL <= 0.0 || s.NoV <= 0.0)
        return vec3(0.0);

    float VoL = clamp(dot(s.view_direction, L), -1.0, 1.0);
    float inv_len = inversesqrt(max(2.0 + 2.0 * VoL, 1e-6));
    float NoH = clamp((s.NoV + NoL) * inv_len, 0.0, 1.0);
    float VoH = clamp((1.0 + VoL) * inv_len, 0.0, 1.0);
    float DVis = distribution_visibility_ggx(s, NoH, NoL);

    vec3 F = fresnel_schlick(VoH, s.F0);
    vec3 Fr = DVis * F;
    vec3 Fd = (1.0 - F) * s.diffuse_color;

    return (Fd + Fr) * radiance * NoL;
}


vec3 evaluate_directional_light(surface_t s, light_t light)
{
    vec3 L = -light.direction_vs;
    vec3 radiance = light.color * light.intensity;
    return evaluate_brdf(s, L, radiance);
}


float distance_attenuation(float distance_sq, float inverse_radius_sq)
{
    float f = distance_sq * inverse_radius_sq;
    float cutoff = max(1.0 - f * f, 0.0);
    return (cutoff * cutoff) / max(distance_sq, 1e-4);
}


float angular_attenuation(float cos_theta, float angle_scale, float angle_offset)
{
    float a = clamp(fma(cos_theta, angle_scale, angle_offset), 0.0, 1.0);
    return a * a;
}


vec3 evaluate_point_light(surface_t s, light_t light)
{
    vec3 to_light = light.position_vs - s.position;
    float distance_sq = dot(to_light, to_light);
    if (distance_sq <= 1e-8 ||
        distance_sq * light.inverse_radius_sq >= 1.0)
    {
        return vec3(0.0);
    }

    vec3 L = to_light * inversesqrt(distance_sq);
    float attenuation = distance_attenuation(distance_sq, light.inverse_radius_sq);
    vec3 radiance = light.color * (light.intensity * attenuation);
    return evaluate_brdf(s, L, radiance);
}


vec3 evaluate_spot_light(surface_t s, light_t light)
{
    vec3 to_light = light.position_vs - s.position;
    float d2 = dot(to_light, to_light);
    if (d2 <= 1e-8 ||
        d2 * light.inverse_radius_sq >= 1.0)
    {
        return vec3(0.0);
    }

    vec3 L = to_light * inversesqrt(d2);
    float cos_theta = dot(light.direction_vs, -L);
    float angle_att = angular_attenuation(cos_theta, light.angle_scale, light.angle_offset);

    if (angle_att <= 0.0)
        return vec3(0.0);

    float distance_att = distance_attenuation(d2, light.inverse_radius_sq);
    float attenuation = distance_att * angle_att;

    vec3 radiance = light.color * (light.intensity * attenuation);
    return evaluate_brdf(s, L, radiance);
}


#endif