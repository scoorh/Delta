#include <core/types.h>


namespace math
{
    vector2_t operator+(const vector2_t &a, const vector2_t &b)
    {
        return {
            .x = a.x + b.x,
            .y = a.y + b.y
        };
    }


    vector2_t operator+(const vector2_t &a, const f32 b)
    {
        return {
            .x = a.x + b,
            .y = a.y + b
        };
    }


    vector2_t operator+(const f32 a, const vector2_t &b)
    {
        return b + a;
    }


    vector2_t &operator+=(vector2_t &a, const vector2_t &b)
    {
        a = a + b;
        return a;
    }


    vector2_t &operator+=(vector2_t &a, const f32 b)
    {
        a = a + b;
        return a;
    }


    vector2_t operator-(const vector2_t &a, const vector2_t &b)
    {
        return {
            .x = a.x - b.x,
            .y = a.y - b.y
        };
    }


    vector2_t operator-(const vector2_t &a, const f32 b)
    {
        return {
            .x = a.x - b,
            .y = a.y - b
        };
    }


    vector2_t operator-(const f32 a, const vector2_t &b)
    {
        return {
            .x = a - b.x,
            .y = a - b.y
        };
    }


    vector2_t &operator-=(vector2_t &a, const vector2_t &b)
    {
        a = a - b;
        return a;
    }


    vector2_t &operator-=(vector2_t &a, const f32 b)
    {
        a = a - b;
        return a;
    }


    vector2_t operator*(const vector2_t &a, const vector2_t &b)
    {
        return {
            .x = a.x * b.x,
            .y = a.y * b.y
        };
    }


    vector2_t operator*(const vector2_t &a, const f32 b)
    {
        return {
            .x = a.x * b,
            .y = a.y * b
        };
    }


    vector2_t operator*(const f32 a, const vector2_t &b)
    {
        return b * a;
    }


    vector2_t &operator*=(vector2_t &a, const vector2_t &b)
    {
        a = a * b;
        return a;
    }


    vector2_t &operator*=(vector2_t &a, const f32 b)
    {
        a = a * b;
        return a;
    }
}
