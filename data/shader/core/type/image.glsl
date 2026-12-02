#ifndef image_glsl
#define image_glsl


layout(set = sampled_image_array_set, binding = sampled_image_array_binding)
uniform texture2D sampled_image_array[];


layout(set = sampled_image_array_set, binding = sampled_image_array_binding)
uniform utexture2D sampled_uimage_array[];


layout(set = sampler_array_set, binding = sampler_array_binding)
uniform sampler samplers[];


vec4 texel_fetch(uint i, ivec2 p) { return texelFetch(sampled_image_array[i], p, 0); }
uvec4 utexel_fetch(uint i, ivec2 p) { return texelFetch(sampled_uimage_array[i], p, 0); }


#endif