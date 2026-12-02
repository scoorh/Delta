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


namespace math
{
    quaternion_t operator+(const quaternion_t &a, const quaternion_t &b)
    {
        return {
            .sse = _mm_add_ps(a.sse, b.sse)
        };
    }


    quaternion_t &operator+=(quaternion_t &a, const quaternion_t &b)
    {
        a = a + b;
        return a;
    }


    quaternion_t operator-(const quaternion_t &a, const quaternion_t &b)
    {
        return {
            .sse = _mm_sub_ps(a.sse, b.sse)
        };
    }


    quaternion_t &operator-=(quaternion_t &a, const quaternion_t &b)
    {
        a = a - b;
        return a;
    }


    quaternion_t operator*(const quaternion_t &a, const quaternion_t &b)
    {
        return {{
            a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z,
            a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y,
            a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
            a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w
        }};
    }


    quaternion_t operator*(const quaternion_t &a, const f32 b)
    {
        return {
            .sse = _mm_mul_ps(a.sse, _mm_set1_ps(b))
        };
    }


    quaternion_t operator*(const f32 a, const quaternion_t &b)
    {
        return b * a;
    }


    quaternion_t &operator*=(quaternion_t &a, const quaternion_t &b)
    {
        a = a * b;
        return a;
    }


    quaternion_t &operator*=(quaternion_t &a, const f32 b)
    {
        a = a * b;
        return a;
    }
}
