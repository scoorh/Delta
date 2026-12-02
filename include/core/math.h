#pragma once


// ==================================================
// math constants
// ==================================================
namespace math
{
    constexpr f32 infinity = 1e30f;
    constexpr f32 epsilon = 1.192092896e-07f;

    constexpr f32 pi = 3.14159265358979323846f;
    constexpr f32 two_pi = pi * 2.0f;
    constexpr f32 four_pi = pi * 4.0f;
    constexpr f32 three_half_pi = pi * 1.5f;
    constexpr f32 half_pi = pi / 2.0f;
    constexpr f32 third_pi = pi / 3.0f;
    constexpr f32 quarter_pi = pi / 4.0f;
    constexpr f32 sixth_pi = pi / 6.0f;
    constexpr f32 one_over_pi = 1.0f / pi;
    constexpr f32 one_over_two_pi = 1.0f / two_pi;
    constexpr f32 one_over_four_pi = 1.0f / four_pi;
    constexpr f32 pi_over_180 = pi / 180.0f;
    constexpr f32 _180_over_pi = 180.0f / pi;

    constexpr f32 e = 2.71828182845904523536f;
    constexpr f32 one_over_e = 0.36787944117144232160f;
    constexpr f32 ln_two = 0.69314718055994530942f;
    constexpr f32 ln_ten = 2.30258509299404568402f;
    constexpr f32 log2_e = 1.44269504088896340736f;
    constexpr f32 log10_e = 0.43429448190325182765f;

    constexpr f32 sqrt_two = 1.414213562373f;
    constexpr f32 sqrt_three = 1.7320508075688772f;
    constexpr f32 sqrt_five = 2.23606797749978969641f;
    constexpr f32 sqrt_pi = 1.77245385090551602730f;
    constexpr f32 sqrt_one_over_two = 0.7071067811865476f;
    constexpr f32 sqrt_one_over_three = 0.5773502691896257f;
    constexpr f32 one_over_sqrt_pi = 0.56418958354775628695f;
    constexpr f32 one_over_sqrt_two_pi = 0.39894228040143267794f;

    constexpr f32 golden_ratio = 1.61803398874989484820f;
    constexpr f32 euler_mascheroni = 0.57721566490153286061f;
}


// ==================================================
// math types
// ==================================================
namespace math
{
    // ==================================================
    // linear color
    // ==================================================
    struct linear_color_t
    {
        u16 r;
        u16 g;
        u16 b;
        u16 a;
    };
    static_assert(alignof(linear_color_t) == alignof(u16));


    // ==================================================
    // vector2
    // ==================================================
    union vector2_t
    {
        struct
        {
            f32 x;
            f32 y;
        };

        f32 array[2];
    };


    // ==================================================
    // vector3
    // ==================================================
    union vector3_t
    {
        struct
        {
            f32 x;
            f32 y;
            f32 z;
        };

        f32 array[3];
    };


    // ==================================================
    // vector4
    // ==================================================
    union vector4_t
    {
        struct
        {
            f32 x;
            f32 y;
            f32 z;
            f32 w;
        };

        f32 array[4];
        __m128 sse;
    };


    // ==================================================
    // quaternion
    // ==================================================
    union quaternion_t
    {
        struct
        {
            f32 w;
            f32 x;
            f32 y;
            f32 z;
        };

        f32 array[4];
        __m128 sse;
    };


    // ==================================================
    // matrix4x4
    // ==================================================
    union matrix4x4_t
    {
        struct
        {
            f32 _00, _01, _02, _03;
            f32 _10, _11, _12, _13;
            f32 _20, _21, _22, _23;
            f32 _30, _31, _32, _33;
        };

        f32 array[16];
        vector4_t columns[4];
    };
}


// ==================================================
// quaternion functions
// ==================================================
namespace math::quaternion
{
    quaternion_t from_euler(f32 pitch, f32 yaw, f32 roll);
}


// ==================================================
// linear color functions
// ==================================================
namespace math::linear_color
{
    vector3_t from_srgb(u8 r, u8 g, u8 b);
}


// ==================================================
// vector4 functions
// ==================================================
namespace math::vector4
{
    vector4_t zero();

    f32 dot(const vector4_t &a, const vector4_t &b);
    vector4_t cross(const vector4_t &a, const vector4_t &b);

    vector4_t normalize(const vector4_t &a);

    vector4_t add(const vector4_t &a, const vector4_t &b);
    vector4_t add(const vector4_t &a, f32 v);

    vector4_t subtract(const vector4_t &a, const vector4_t &b);
    vector4_t subtract(const vector4_t &a, f32 v);

    vector4_t multiply(const vector4_t &a, const vector4_t &b);
    vector4_t multiply(const vector4_t &a, f32 v);
}


// ==================================================
// math operators
// ==================================================
namespace math
{
    vector2_t operator+(const vector2_t &a, const vector2_t &b);
    vector2_t operator+(const vector2_t &a, f32 b);
    vector2_t operator+(f32 a, const vector2_t &b);
    vector2_t &operator+=(vector2_t &a, const vector2_t &b);
    vector2_t &operator+=(vector2_t &a, f32 b);

    vector2_t operator-(const vector2_t &a, const vector2_t &b);
    vector2_t operator-(const vector2_t &a, f32 b);
    vector2_t operator-(f32 a, const vector2_t &b);
    vector2_t &operator-=(vector2_t &a, const vector2_t &b);
    vector2_t &operator-=(vector2_t &a, f32 b);

    vector2_t operator*(const vector2_t &a, const vector2_t &b);
    vector2_t operator*(const vector2_t &a, f32 b);
    vector2_t operator*(f32 a, const vector2_t &b);
    vector2_t &operator*=(vector2_t &a, const vector2_t &b);
    vector2_t &operator*=(vector2_t &a, f32 b);

    vector3_t operator+(const vector3_t &a, const vector3_t &b);
    vector3_t operator+(const vector3_t &a, f32 b);
    vector3_t operator+(f32 a, const vector3_t &b);
    vector3_t &operator+=(vector3_t &a, const vector3_t &b);
    vector3_t &operator+=(vector3_t &a, f32 b);

    vector3_t operator-(const vector3_t &a, const vector3_t &b);
    vector3_t operator-(const vector3_t &a, f32 b);
    vector3_t operator-(f32 a, const vector3_t &b);
    vector3_t &operator-=(vector3_t &a, const vector3_t &b);
    vector3_t &operator-=(vector3_t &a, f32 b);

    vector3_t operator*(const vector3_t &a, const vector3_t &b);
    vector3_t operator*(const vector3_t &a, f32 b);
    vector3_t operator*(f32 a, const vector3_t &b);
    vector3_t &operator*=(vector3_t &a, const vector3_t &b);
    vector3_t &operator*=(vector3_t &a, f32 b);

    vector4_t operator+(const vector4_t &a, const vector4_t &b);
    vector4_t operator+(const vector4_t &a, f32 b);
    vector4_t operator+(f32 a, const vector4_t &b);
    vector4_t &operator+=(vector4_t &a, const vector4_t &b);
    vector4_t &operator+=(vector4_t &a, f32 b);

    vector4_t operator-(const vector4_t &a, const vector4_t &b);
    vector4_t operator-(const vector4_t &a, f32 b);
    vector4_t operator-(f32 a, const vector4_t &b);
    vector4_t &operator-=(vector4_t &a, const vector4_t &b);
    vector4_t &operator-=(vector4_t &a, f32 b);

    vector4_t operator*(const vector4_t &a, const vector4_t &b);
    vector4_t operator*(const vector4_t &a, f32 b);
    vector4_t operator*(f32 a, const vector4_t &b);
    vector4_t &operator*=(vector4_t &a, const vector4_t &b);
    vector4_t &operator*=(vector4_t &a, f32 b);

    matrix4x4_t operator+(const matrix4x4_t &a, const matrix4x4_t &b);
    matrix4x4_t &operator+=(matrix4x4_t &a, const matrix4x4_t &b);
    matrix4x4_t operator-(const matrix4x4_t &a, const matrix4x4_t &b);
    matrix4x4_t &operator-=(matrix4x4_t &a, const matrix4x4_t &b);
    matrix4x4_t operator*(const matrix4x4_t &a, const matrix4x4_t &b);
    vector4_t operator*(const matrix4x4_t &a, const vector4_t &b);
    matrix4x4_t operator*(const matrix4x4_t &a, f32 b);
    matrix4x4_t operator*(f32 a, const matrix4x4_t &b);
    matrix4x4_t &operator*=(matrix4x4_t &a, const matrix4x4_t &b);
    matrix4x4_t &operator*=(matrix4x4_t &a, f32 b);

    quaternion_t operator+(const quaternion_t &a, const quaternion_t &b);
    quaternion_t &operator+=(quaternion_t &a, const quaternion_t &b);
    quaternion_t operator-(const quaternion_t &a, const quaternion_t &b);
    quaternion_t &operator-=(quaternion_t &a, const quaternion_t &b);
    quaternion_t operator*(const quaternion_t &a, const quaternion_t &b);
    quaternion_t operator*(const quaternion_t &a, f32 b);
    quaternion_t operator*(f32 a, const quaternion_t &b);
    quaternion_t &operator*=(quaternion_t &a, const quaternion_t &b);
    quaternion_t &operator*=(quaternion_t &a, f32 b);
}


// ==================================================
// matrix4x4 functions
// ==================================================
namespace math::matrix4x4
{
    matrix4x4_t zero();
    matrix4x4_t identity();

    matrix4x4_t translation(f32 x, f32 y, f32 z);
    matrix4x4_t scaling(f32 uniform_s);
    matrix4x4_t rotation(const quaternion_t &q);
    matrix4x4_t world_transform(f32 tx, f32 ty, f32 tz, f32 uniform_s, const quaternion_t &q);

    matrix4x4_t perspective(f32 aspect_ratio, f32 field_of_view, f32 near_z);
    matrix4x4_t inverse_perspective(f32 aspect_ratio, f32 field_of_view, f32 near_z);

    matrix4x4_t look_at(f32 ex, f32 ey, f32 ez, f32 tx, f32 ty, f32 tz, f32 ux, f32 uy, f32);
    matrix4x4_t look_at(const vector4_t &from, const quaternion_t &q);
    matrix4x4_t look_at(f32 ex, f32 ey, f32 ez, const quaternion_t &q);

    matrix4x4_t multiply(const matrix4x4_t &a, const matrix4x4_t &b);
}


// ==================================================
// math functions
// ==================================================
namespace math
{
    constexpr u32 divide_round_up(const u32 v, const u32 d)
    {
        assert(d != 0);
        return v / d + (v % d != 0);
    }


    inline u32 min(const u32 a, const u32 b)
    {
        return a < b ? a : b;
    }


    inline f32 log2(const f32 v)
    {
        assert(v > 0.0f);
        return ::log2f(v);
    }


    inline f32 expm1(const f32 v)
    {
        return ::expm1f(v);
    }


    inline f32 abs(const f32 v)
    {
        return ::fabsf(v);
    }


    inline b8 is_finite(const f32 v)
    {
        return __builtin_isfinite(v);
    }


    inline f32 tan(const f32 v)
    {
        return ::tanf(v);
    }


    inline f32 cos(const f32 v)
    {
        return ::cosf(v);
    }


    inline f32 sin(const f32 v)
    {
        return ::sinf(v);
    }


    inline f32 seconds_to_miliseconds(const f32 s)
    {
        return s * 1000.0f;
    }


    inline f32 miliseconds_to_seconds(const f32 ms)
    {
        return ms * 0.001f;
    }


    inline u64 miliseconds_to_nanoseconds(const u64 ms)
    {
        assert(ms <= (~u64{0}) / 1000000);
        return ms * 1000000;
    }


    inline f32 degree_to_radian(const f32 d)
    {
        return d * pi_over_180;
    }


    inline f32 radian_to_degree(const f32 r)
    {
        return r * _180_over_pi;
    }


    inline u32 pack_rgba(const u8 r, const u8 g, const u8 b, const u8 a)
    {
        return ((u32) a << 24) | (u32) b << 16 | (u32) g << 8 | (u32) r;
    }


    inline f32 fmod(const f32 a, const f32 b)
    {
        return ::fmodf(a, b);
    }


    template<typename T>
    T clamp(T c, const T min, const T max)
    {
        assert(!(max < min));
        c = c < min ? min : c;
        c = c > max ? max : c;
        return c;
    }
}
