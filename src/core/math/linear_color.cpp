#include "core/types.h"


static f32 srgb_to_linear(u8 v);


namespace math::linear_color
{
    vector3_t from_srgb(const u8 r, const u8 g, const u8 b)
    {
        return  {{
            srgb_to_linear(r),
            srgb_to_linear(g),
            srgb_to_linear(b)
        }};
    }
}


static f32 srgb_to_linear(const u8 v)
{
    const f32 c = static_cast<float>(v) / 255.0f;
    return c <= 0.04045f
        ? c / 12.92f
        : powf((c + 0.055f) / 1.055f, 2.4f);
}