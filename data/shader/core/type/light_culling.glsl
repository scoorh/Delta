#ifndef LIGHT_CULLING_GLSL
#define LIGHT_CULLING_GLSL


const uint tile_size = 16;
const uint max_lights_per_tile = 128;


uvec2 get_tile_count()
{
    return (uvec2(viewport_size()) + tile_size - 1u) / tile_size;
}


uint get_tile_index(uvec2 tile)
{
    return tile.y * get_tile_count().x + tile.x;
}


uint get_tile_light_offset(uint tile_index)
{
    return tile_index * max_lights_per_tile;
}


#endif