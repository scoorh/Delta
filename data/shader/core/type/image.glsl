#ifndef IMAGE_GLSL
#define IMAGE_GLSL


layout(set = SAMPLED_IMAGE_ARRAY_SET, binding = SAMPLED_IMAGE_ARRAY_BINDING)
uniform texture2D sampled_image_array[];


layout(set = SAMPLED_IMAGE_ARRAY_SET, binding = SAMPLED_IMAGE_ARRAY_BINDING)
uniform utexture2D sampled_uimage_array[];


layout(set = SAMPLER_ARRAY_SET, binding = SAMPLER_ARRAY_BINDING)
uniform sampler samplers[];


vec4 texel_fetch(uint i, ivec2 p) { return texelFetch(sampled_image_array[i], p, 0); }
uvec4 utexel_fetch(uint i, ivec2 p) { return texelFetch(sampled_uimage_array[i], p, 0); }


#endif