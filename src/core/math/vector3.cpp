#include <core/types.h>


namespace math
{
    vector3_t operator+(const vector3_t &a, const vector3_t &b)
    {
        return {
            .x = a.x + b.x,
            .y = a.y + b.y,
            .z = a.z + b.z
        };
    }


    vector3_t operator+(const vector3_t &a, const f32 b)
    {
        return {
            .x = a.x + b,
            .y = a.y + b,
            .z = a.z + b
        };
    }


    vector3_t operator+(const f32 a, const vector3_t &b)
    {
        return b + a;
    }


    vector3_t &operator+=(vector3_t &a, const vector3_t &b)
    {
        a = a + b;
        return a;
    }


    vector3_t &operator+=(vector3_t &a, const f32 b)
    {
        a = a + b;
        return a;
    }


    vector3_t operator-(const vector3_t &a, const vector3_t &b)
    {
        return {
            .x = a.x - b.x,
            .y = a.y - b.y,
            .z = a.z - b.z
        };
    }


    vector3_t operator-(const vector3_t &a, const f32 b)
    {
        return {
            .x = a.x - b,
            .y = a.y - b,
            .z = a.z - b
        };
    }


    vector3_t operator-(const f32 a, const vector3_t &b)
    {
        return {
            .x = a - b.x,
            .y = a - b.y,
            .z = a - b.z
        };
    }


    vector3_t &operator-=(vector3_t &a, const vector3_t &b)
    {
        a = a - b;
        return a;
    }


    vector3_t &operator-=(vector3_t &a, const f32 b)
    {
        a = a - b;
        return a;
    }


    vector3_t operator*(const vector3_t &a, const vector3_t &b)
    {
        return {
            .x = a.x * b.x,
            .y = a.y * b.y,
            .z = a.z * b.z
        };
    }


    vector3_t operator*(const vector3_t &a, const f32 b)
    {
        return {
            .x = a.x * b,
            .y = a.y * b,
            .z = a.z * b
        };
    }


    vector3_t operator*(const f32 a, const vector3_t &b)
    {
        return b * a;
    }


    vector3_t &operator*=(vector3_t &a, const vector3_t &b)
    {
        a = a * b;
        return a;
    }


    vector3_t &operator*=(vector3_t &a, const f32 b)
    {
        a = a * b;
        return a;
    }
}
