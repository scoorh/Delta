#include <core/types.h>


namespace math::quaternion
{
    quaternion_t from_euler(const f32 pitch, const f32 yaw, const f32 roll)
    {
        const f32 cx = math::cos(pitch * 0.5f);
        const f32 sx = math::sin(pitch * 0.5f);
        const f32 cy = math::cos(yaw * 0.5f);
        const f32 sy = math::sin(yaw * 0.5f);
        const f32 cz = math::cos(roll * 0.5f);
        const f32 sz = math::sin(roll * 0.5f);
        return {
            {
                cx * cy * cz + sx * sy * sz,
                sx * cy * cz - cx * sy * sz,
                cx * sy * cz + sx * cy * sz,
                cx * cy * sz - sx * sy * cz
            }
        };
    }
}
